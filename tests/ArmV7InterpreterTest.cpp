#include "ArmV7Cpu.h"

#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

class TestMemory final : public aot::cpu::InstructionMemory {
public:
    void Put(std::uint32_t address, std::uint32_t instruction) {
        const std::size_t index = static_cast<std::size_t>(address / 4U);
        if (index >= words_.size()) words_.resize(index + 1U, 0U);
        words_[index] = instruction;
    }

    [[nodiscard]] bool Read32(std::uint32_t address, std::uint32_t& value) const noexcept override {
        if ((address & 3U) != 0U) return false;
        const std::size_t index = static_cast<std::size_t>(address / 4U);
        if (index >= words_.size()) return false;
        value = words_[index];
        return true;
    }

private:
    std::vector<std::uint32_t> words_;
};

bool Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

std::uint32_t EncodeDataProcessingImmediate(
    std::uint32_t opcode, bool set_flags, std::uint32_t rn,
    std::uint32_t rd, std::uint32_t immediate) {
    return 0xE2000000U | ((opcode & 0xFU) << 21U) |
           (set_flags ? (1U << 20U) : 0U) | ((rn & 0xFU) << 16U) |
           ((rd & 0xFU) << 12U) | (immediate & 0xFFU);
}

bool ExecuteOne(
    aot::cpu::CpuState& state,
    const TestMemory& memory,
    aot::cpu::StepStatus expected = aot::cpu::StepStatus::Executed) {
    const auto result = aot::cpu::ArmV7Interpreter::StepA32(state, memory);
    if (result.status != expected) {
        std::cerr << "Expected " << aot::cpu::GetStepStatusName(expected)
                  << ", got " << aot::cpu::GetStepStatusName(result.status)
                  << " at 0x" << std::hex << result.instruction_address << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main() {
    using namespace aot::cpu;
    constexpr std::uint32_t kBase = 0x1000U;

    // Register reset and immediate arithmetic.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE3A00005U);       // MOV r0, #5
        memory.Put(kBase + 4U, 0xE2801003U);  // ADD r1, r0, #3
        memory.Put(kBase + 8U, 0xE2912001U);  // ADDS r2, r1, #1
        memory.Put(kBase + 12U, 0xE3520009U); // CMP r2, #9
        memory.Put(kBase + 16U, 0xE2423004U); // SUB r3, r2, #4
        CpuState state;
        state.Reset(kBase);
        if (!Check(state.cpsr == kCpsrModeUser, "reset uses documented user-mode placeholder")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 5U, "MOV immediate executes")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[1] == 8U, "ADD immediate executes")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 9U, "ADDS immediate executes")) return EXIT_FAILURE;
        if (!Check((state.cpsr & (kCpsrFlagN | kCpsrFlagZ | kCpsrFlagC | kCpsrFlagV)) == 0U,
                   "ADDS updates result and flags")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory), "CMP immediate executes")) return EXIT_FAILURE;
        if (!Check(state.GetFlag(kCpsrFlagZ) && state.GetFlag(kCpsrFlagC), "CMP sets Z and no-borrow C")) return EXIT_FAILURE;
        if (!Check(state.registers[0] == 5U && state.registers[2] == 9U, "CMP does not write a destination")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[3] == 5U, "SUB immediate executes")) return EXIT_FAILURE;
    }

    // Immediate expansion, carry, and signed overflow.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE3A00102U);      // MOV r0, #0x80000000
        memory.Put(kBase + 4U, 0xE2910001U); // ADDS r0, r1, #1
        CpuState state;
        state.Reset(kBase);
        state.registers[1] = 0x7FFFFFFFU;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0x80000000U,
                   "rotated immediate is expanded correctly")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.GetFlag(kCpsrFlagN) && state.GetFlag(kCpsrFlagV),
                   "ADDS detects signed overflow and negative result")) return EXIT_FAILURE;
        if (!Check(!state.GetFlag(kCpsrFlagC) && !state.GetFlag(kCpsrFlagZ),
                   "overflow case leaves C and Z clear")) return EXIT_FAILURE;
    }
    {
        TestMemory memory;
        memory.Put(kBase, 0xE2910001U); // ADDS r0, r1, #1
        CpuState state;
        state.Reset(kBase);
        state.registers[1] = 0xFFFFFFFFU;
        if (!Check(ExecuteOne(state, memory), "ADDS carry case executes")) return EXIT_FAILURE;
        if (!Check(state.registers[0] == 0U && state.GetFlag(kCpsrFlagZ) &&
                   state.GetFlag(kCpsrFlagC) && !state.GetFlag(kCpsrFlagV),
                   "ADDS detects unsigned carry without signed overflow")) return EXIT_FAILURE;
    }

    // Shifted register operand and architectural PC read.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE1A04185U);       // MOV r4, r5, LSL #3
        memory.Put(kBase + 4U, 0xE1B00021U);  // MOVS r0, r1, LSR #32
        memory.Put(kBase + 8U, 0xE1B00061U);  // MOVS r0, r1, RRX
        memory.Put(kBase + 12U, 0xE1A0200FU); // MOV r2, pc
        CpuState state;
        state.Reset(kBase);
        state.registers[5] = 3U;
        state.registers[1] = 0x80000001U;
        if (!Check(ExecuteOne(state, memory) && state.registers[4] == 24U, "LSL with odd immediate shift amount executes")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0U &&
                   state.GetFlag(kCpsrFlagC) && state.GetFlag(kCpsrFlagZ),
                   "LSR #32 carries original bit 31")) return EXIT_FAILURE;
        state.cpsr |= kCpsrFlagC;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0xC0000000U,
                   "RRX shifts in old carry")) return EXIT_FAILURE;
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == kBase + 20U,
                   "A32 PC operand reads current address plus eight")) return EXIT_FAILURE;
    }

    // ASR #32, ROR, and immediate-rotation carry-out cases.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE1B00041U);       // MOVS r0, r1, ASR #32
        memory.Put(kBase + 4U, 0xE1B00261U);  // MOVS r0, r1, ROR #4
        memory.Put(kBase + 8U, 0xE3B00102U);  // MOVS r0, #0x80000000
        CpuState state;
        state.Reset(kBase);
        state.registers[1] = 0x80000001U;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0xFFFFFFFFU &&
                   state.GetFlag(kCpsrFlagN) && state.GetFlag(kCpsrFlagC),
                   "ASR #32 sign fills and exports the sign bit")) return EXIT_FAILURE;
        state.registers[15] = kBase + 4U;
        state.registers[1] = 0x12345678U;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0x81234567U &&
                   state.GetFlag(kCpsrFlagC), "ROR #4 rotates and exports result bit 31")) return EXIT_FAILURE;
        state.registers[15] = kBase + 8U;
        state.cpsr &= ~kCpsrFlagC;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0x80000000U &&
                   state.GetFlag(kCpsrFlagC), "rotated immediate sets carry from expanded bit 31")) return EXIT_FAILURE;
    }

    // All supported A32 ALU operation codes, including test-only operations.
    {
        TestMemory memory;
        CpuState state;
        state.Reset(kBase);
        state.registers[1] = 5U;
        memory.Put(kBase, EncodeDataProcessingImmediate(3U, false, 1U, 2U, 3U)); // RSB
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xFFFFFFFEU, "RSB computes imm minus Rn")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.cpsr |= kCpsrFlagC;
        memory.Put(kBase, EncodeDataProcessingImmediate(5U, true, 1U, 2U, 3U)); // ADC
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 9U, "ADC includes carry-in")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.cpsr &= ~kCpsrFlagC;
        memory.Put(kBase, EncodeDataProcessingImmediate(6U, true, 1U, 2U, 3U)); // SBC
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 1U, "SBC includes borrow-in")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.cpsr &= ~kCpsrFlagC;
        memory.Put(kBase, EncodeDataProcessingImmediate(7U, false, 1U, 2U, 3U)); // RSC
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xFFFFFFFDU, "RSC reverses subtraction and includes borrow")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 0xF0U;
        memory.Put(kBase, EncodeDataProcessingImmediate(0U, false, 1U, 2U, 0x0FU)); // AND
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0U, "AND immediate executes")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        memory.Put(kBase, EncodeDataProcessingImmediate(1U, false, 1U, 2U, 0x0FU)); // EOR
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xFFU, "EOR immediate executes")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        memory.Put(kBase, EncodeDataProcessingImmediate(12U, false, 1U, 2U, 0x0FU)); // ORR
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xFFU, "ORR immediate executes")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 0xFFU;
        memory.Put(kBase, EncodeDataProcessingImmediate(14U, false, 1U, 2U, 0x0FU)); // BIC
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xF0U, "BIC clears selected bits")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        memory.Put(kBase, EncodeDataProcessingImmediate(15U, false, 0U, 2U, 0x0FU)); // MVN
        if (!Check(ExecuteOne(state, memory) && state.registers[2] == 0xFFFFFFF0U, "MVN complements operand")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 0x10U;
        state.cpsr |= kCpsrFlagC;
        memory.Put(kBase, EncodeDataProcessingImmediate(8U, true, 1U, 0U, 0x08U)); // TST
        if (!Check(ExecuteOne(state, memory) && state.GetFlag(kCpsrFlagZ) && state.GetFlag(kCpsrFlagC),
                   "TST sets logical flags and preserves immediate shifter carry")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 0x55U;
        memory.Put(kBase, EncodeDataProcessingImmediate(9U, true, 1U, 0U, 0x55U)); // TEQ
        if (!Check(ExecuteOne(state, memory) && state.GetFlag(kCpsrFlagZ), "TEQ detects equal operands")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 0xFFFFFFFFU;
        memory.Put(kBase, EncodeDataProcessingImmediate(11U, true, 1U, 0U, 1U)); // CMN
        if (!Check(ExecuteOne(state, memory) && state.GetFlag(kCpsrFlagZ) && state.GetFlag(kCpsrFlagC),
                   "CMN sets zero and carry on wraparound")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.registers[1] = 9U;
        memory.Put(kBase, EncodeDataProcessingImmediate(10U, true, 1U, 0U, 9U)); // CMP
        if (!Check(ExecuteOne(state, memory) && state.GetFlag(kCpsrFlagZ), "CMP test opcode executes")) return EXIT_FAILURE;
    }

    // Conditional execution advances PC without committing destination changes.
    {
        TestMemory memory;
        memory.Put(kBase, 0x03A00001U); // MOVEQ r0, #1
        CpuState state;
        state.Reset(kBase);
        if (!Check(ExecuteOne(state, memory, StepStatus::ConditionFailed), "EQ fails when Z is clear")) return EXIT_FAILURE;
        if (!Check(state.registers[0] == 0U && state.registers[15] == kBase + 4U,
                   "failed condition preserves Rd and advances PC")) return EXIT_FAILURE;
        state.registers[15] = kBase;
        state.cpsr |= kCpsrFlagZ;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 1U,
                   "EQ instruction executes when Z is set")) return EXIT_FAILURE;
    }

    // Verify every standard A32 condition code against a known NZCV state.
    {
        constexpr bool expected[15] = {
            false, true, true, false, true, false, false, true,
            true, false, false, true, false, true, true
        };
        for (std::uint32_t condition = 0U; condition < 15U; ++condition) {
            TestMemory memory;
            memory.Put(kBase, ((condition << 28U) | 0x03A00001U)); // conditional MOV r0, #1
            CpuState state;
            state.Reset(kBase);
            state.cpsr |= kCpsrFlagN | kCpsrFlagC; // N=1, Z=0, C=1, V=0
            const auto status = expected[condition] ? StepStatus::Executed : StepStatus::ConditionFailed;
            if (!Check(ExecuteOne(state, memory, status), "condition code returns expected pass/fail result")) return EXIT_FAILURE;
            if (!Check(state.registers[0] == (expected[condition] ? 1U : 0U),
                       "condition code commits or skips instruction as expected")) return EXIT_FAILURE;
            if (!Check(state.registers[15] == kBase + 4U, "conditional instruction advances next-fetch PC")) return EXIT_FAILURE;
        }
    }

    // Branch, branch-with-link, negative displacement, and LR semantics.
    {
        TestMemory memory;
        memory.Put(kBase, 0xEA000001U);       // B +4 from PC+8
        memory.Put(kBase + 4U, 0xEB000001U);  // BL +4 from PC+8
        memory.Put(kBase + 8U, 0xEAFFFFFEU);  // B back to its own address
        CpuState state;
        state.Reset(kBase);
        if (!Check(ExecuteOne(state, memory) && state.registers[15] == kBase + 12U, "B uses PC+8 and signed offset")) return EXIT_FAILURE;
        state.registers[15] = kBase + 4U;
        if (!Check(ExecuteOne(state, memory) && state.registers[14] == kBase + 8U &&
                   state.registers[15] == kBase + 16U, "BL stores return address and changes PC")) return EXIT_FAILURE;
        state.registers[15] = kBase + 8U;
        if (!Check(ExecuteOne(state, memory) && state.registers[15] == kBase + 8U,
                   "negative branch displacement sign-extends")) return EXIT_FAILURE;
    }

    // Logical flags preserve V; CPSR control bits are not overwritten.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE1B00001U); // MOVS r0, r1
        CpuState state;
        state.Reset(kBase);
        state.registers[1] = 0x80000000U;
        state.cpsr |= kCpsrFlagV | kCpsrFlagC;
        if (!Check(ExecuteOne(state, memory) && state.registers[0] == 0x80000000U &&
                   state.GetFlag(kCpsrFlagN), "MOVS updates result and N")) return EXIT_FAILURE;
        if (!Check(state.GetFlag(kCpsrFlagV) && state.GetFlag(kCpsrFlagC),
                   "logical flag update preserves V and unchanged shifter carry")) return EXIT_FAILURE;
        if (!Check((state.cpsr & kCpsrModeMask) == kCpsrModeUser,
                   "ALU flag updates preserve CPSR mode bits")) return EXIT_FAILURE;
    }

    // Unsupported instructions and invalid execution state must fail without side effects.
    {
        TestMemory memory;
        memory.Put(kBase, 0xE5901000U);       // LDR r1, [r0], not yet implemented
        memory.Put(kBase + 4U, 0xFFFFFFFFU);  // cond=1111 unconditional encoding
        CpuState state;
        state.Reset(kBase);
        state.registers[0] = 0x12345678U;
        const CpuState original = state;
        if (!Check(ExecuteOne(state, memory, StepStatus::UnsupportedInstruction), "LDR is rejected explicitly")) return EXIT_FAILURE;
        if (!Check(state.registers == original.registers && state.cpsr == original.cpsr,
                   "unsupported instruction does not mutate state")) return EXIT_FAILURE;

        state.registers[15] = kBase + 4U;
        if (!Check(ExecuteOne(state, memory, StepStatus::UnsupportedInstruction) &&
                   state.registers[15] == kBase + 4U, "cond=1111 instruction is safely rejected")) return EXIT_FAILURE;

        state.registers[15] = kBase + 2U;
        if (!Check(ExecuteOne(state, memory, StepStatus::MisalignedProgramCounter),
                   "misaligned A32 PC is rejected")) return EXIT_FAILURE;

        state.registers[15] = 0x4000U;
        if (!Check(ExecuteOne(state, memory, StepStatus::MemoryFault), "unmapped instruction fetch is rejected")) return EXIT_FAILURE;

        state.registers[15] = kBase;
        state.cpsr |= kCpsrFlagT;
        if (!Check(ExecuteOne(state, memory, StepStatus::ThumbStateNotSupported) &&
                   state.registers[15] == kBase, "Thumb state is rejected without changing PC")) return EXIT_FAILURE;
    }

    std::cout << "ARMv7 A32 tests passed: state, ALU, flags, shifter, conditions, B/BL, PC rules, and safe rejection.\n";
    return EXIT_SUCCESS;
}
