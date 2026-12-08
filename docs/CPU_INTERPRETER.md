# ARMv7-A guest CPU interpreter — Stage 3B

## Scope of this implementation

This is the first isolated guest CPU execution component. It is deliberately an instruction subset, not a complete ARMv7-A implementation. It is not yet connected to the game loader or a Vita process.

### CPU state

- R0-R15 are stored as 32-bit unsigned registers.
- R15 stores the next instruction-fetch address in the emulator state.
- During the supported A32 data-processing instructions, reads of R15 use the ARM pipeline value: the current instruction address plus eight bytes.
- CPSR stores the N, Z, C, V flags and T state bit used to reject Thumb execution from the A32 entry point.
- Reset initializes the CPSR mode field to a user-mode placeholder for deterministic tests. This is not the actual Vita reset sequence. Banked registers, SPSR, exception modes, interrupt masks, and privilege transitions are not modeled.

### Supported A32 instructions

The data-processing opcode family is implemented for:
- Immediate Operand2 using the A32 rotated 8-bit immediate form.
- Register Operand2 with an immediate shift amount.

The operation codes are AND, EOR, SUB, RSB, ADD, ADC, SBC, RSC, TST, TEQ, CMP, CMN, ORR, MOV, BIC, and MVN.

The supported immediate shifter covers LSL, LSR, ASR, ROR, and RRX special cases. Carry-out is propagated to CPSR for logical operations that set flags. Arithmetic operations calculate carry and signed overflow independently.

Conditional execution supports EQ, NE, CS/HS, CC/LO, MI, PL, VS, VC, HI, LS, GE, LT, GT, LE, and AL.

B and BL use the sign-extended imm24 displacement shifted left two bits and the A32 PC+8 branch base. BL stores the sequential return address (instruction address + 4) in LR.

### Execution contract

InstructionMemory::Read32 must provide an aligned little-endian A32 instruction word or report a fetch fault. This interface is for instruction fetch only; it is not a Vita virtual-memory implementation.

ArmV7Interpreter::StepA32 returns one of:
- Executed
- ConditionFailed
- MemoryFault
- MisalignedProgramCounter
- ThumbStateNotSupported
- UnsupportedInstruction

A condition-failed instruction has no register/flag side effect and advances the instruction address by four bytes. Unsupported encodings, invalid PC alignment, Thumb state, and failed instruction fetches do not advance the PC. The unsupported path does not alter the register/CPSR state.

### Explicit limitations

Not included in this milestone:
- Thumb-2 decode/execution or ARM/Thumb interworking.
- Register-controlled shifts, multiply, media, load/store, block-transfer, swap, exclusive-access, and coprocessor instructions.
- Loads/stores from guest memory, MMU translation, caches, TLB, or memory permissions.
- Full PC destination semantics, exception return, privileged mode banking, SPSR, IRQ/FIQ, and precise exceptions.
- VFP/NEON guest instructions.
- Cycle accuracy, multicore guest synchronization, ARM64 dynamic recompilation, or game execution.

The next CPU milestone should add Thumb-2 and guest memory operations only after this A32 core has been checked against independent architectural reference cases.
