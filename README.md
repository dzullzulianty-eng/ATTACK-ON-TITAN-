# AOT Freedom Emulator

A new Android application and native-engine project focused on one PS Vita title: **Attack on Titan / A.O.T. Wings of Freedom**. The implementation is independently developed in Kotlin, Java, and C++20; this repository does not bundle Vita3K source code.

> **Current state: Stage 3B — initial ARMv7-A A32 interpreter slice.** The project has a testable CPU state and executes a deliberately limited A32 instruction subset. It does not yet boot or emulate the game.

## Implemented

- Android landscape application and Java JNI bridge.
- C++20 native engine and Android/host CMake integration.
- Bounded PSF/PARAM.SFO metadata inspection and AOT regional Title ID allowlist.
- Android Storage Access Framework selection of an extracted game folder.
- Host CPU ABI/HWCAP profiling for Android ARM64 devices.
- ARMv7-A guest register snapshot, CPSR N/Z/C/V handling, A32 condition evaluation, immediate and immediate-shift data-processing operations, and B/BL.
- Separate host-side native tests for game metadata, host CPU capability decoding, and the A32 interpreter slice.

## Initial A32 instruction coverage

The interpreter currently supports:
- All 16 A32 data-processing operation codes in immediate form and in register form with an immediate shift: AND, EOR, SUB, RSB, ADD, ADC, SBC, RSC, TST, TEQ, CMP, CMN, ORR, MOV, BIC, and MVN.
- LSL, LSR, ASR, ROR and RRX immediate shift behavior used by those data-processing operations.
- A32 conditional execution and B/BL branches.
- The A32 pipelined PC read value for the supported data-processing subset.

Unsupported instructions return an explicit status and leave the guest CPU state unchanged. A condition-failed instruction advances the PC without committing instruction side effects.

## Not implemented yet

- Thumb-2 execution and ARM/Thumb interworking.
- Guest data loads/stores, memory translation, alignment behavior, and MMU.
- Banked registers, privileged CPU modes, SPSR, exceptions, interrupts, and coprocessor state.
- VFP/NEON guest instruction execution.
- Complete ARMv7-A instruction coverage or ARM64 JIT.
- Vita kernel, sysmodules, NID resolution, executable authentication/decryption/loading, or game boot.
- Vita GPU/Mali graphics translation, audio, or input emulation.
- Verified APK build and physical-device execution.

## Hardware target

The host target includes Android ARM64 devices across the requested MediaTek Helio G88 through G100 range. Runtime optimizations must be chosen from observed host capabilities and benchmarked on real devices. Mali GPU support is a separate graphics subsystem.

The Vita's ARMv7-A CPU is the **guest** being emulated. The ARM64 CPU in an Android Helio device is the **host** that executes the emulator. Guest ARM instructions are interpreted; they are not run directly as host instructions.

## Game folder inspection

The inspector reads only sce_sys/param.sfo and the first 32 bytes of eboot.bin. It does not copy or modify the selected game directory. To inspect a VPK, extract it with a file manager and select the extracted application directory containing eboot.bin and sce_sys/param.sfo.

See docs/ARCHITECTURE.md, docs/CPU_INTERPRETER.md, docs/HOST_CPU_PROFILING.md, and docs/ROADMAP.md.
