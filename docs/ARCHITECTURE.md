# Architecture — Stage 3B

## Runtime layout

    Android Activity (Kotlin)
            |
            +--> NativeBridge (Java / JNI)
            |       +--> Engine metadata and status
            |       +--> Host CPU capability report
            |       +--> Bounded game-file inspection
            |
            v
    libaot_engine.so (C++20)
            |
            +--> core/Engine
            +--> hardware/HostCpuInfo
            +--> loader/GameLoader
            +--> cpu/ArmV7Cpu
                    +--> 16 guest registers (R0-R15)
                    +--> CPSR N/Z/C/V and T flag handling
                    +--> A32 condition evaluation
                    +--> A32 data-processing / shifter
                    +--> B / BL control flow

## Stage 1 — Android and native foundation

- Android landscape application, C++20 shared library, JNI boundary, Android CMake build, and host-side CMake tests.
- Android SDK/NDK APK build and physical-device launch remain unverified.

## Stage 2 — Game metadata inspector

- The Android Storage Access Framework selects an already extracted game folder.
- The app reads bounded sce_sys/param.sfo data and the first bytes of eboot.bin.
- The native loader validates PSF metadata, checks the configured AOT regional Title IDs, and recognizes limited SELF/ARM ELF32 header prefixes.
- These checks do not authenticate, decrypt, load, or execute a Vita executable.

## Stage 3A — Host CPU capability detection

- Host process ABI, online logical CPU count, and Linux/Android HWCAP flags are detected independently of the guest CPU.
- The UI displays supported ARM host features when the operating system reports them.
- The worker limit is advisory; no thread pool or forced host affinity is created.

## Stage 3B — Initial ARMv7-A A32 interpreter slice

- CpuState stores R0-R15 and CPSR. R15 stores the next fetch address internally; supported A32 data-processing instructions read PC as current instruction address + 8.
- The initial reset mode is a user-mode placeholder for isolated interpreter tests. It is not the Vita boot state and does not implement banked registers.
- A32 condition codes EQ through AL are evaluated from CPSR N/Z/C/V.
- The A32 data-processing family is executed for immediate operands and register operands with immediate shifts.
- Arithmetic carry and signed overflow are calculated separately. Logical flag updates preserve V and use the shifter carry-out.
- B and BL use a sign-extended 24-bit displacement, PC+8 base, and LR=instruction address+4 for BL.
- Unrecognized encodings, Thumb state, misaligned PC, and instruction-fetch faults return explicit statuses. Unsupported encodings do not mutate state.

## Guest CPU and host CPU are different

The PS Vita guest uses an ARMv7-A 32-bit execution model. Supported guest instructions are decoded and interpreted in C++ on the Android host. Host NEON/ASIMD detection does not implement guest NEON execution.

## Deliberately not implemented

This milestone is not a complete ARMv7-A CPU. Thumb-2, load/store instructions, memory translation, banked registers, privileged modes, SPSR, exception entry/return, interrupts, VFP/NEON, and cycle-accurate timing remain future work. The interpreter is not connected to the Vita loader and cannot boot the game.
