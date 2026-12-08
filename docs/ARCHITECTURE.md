# Architecture — Stage 3C

## Runtime layout

    Android Activity (Kotlin)
            |
            +--> Android system snapshot
            |       +--> ActivityManager.MemoryInfo
            |       +--> isLowRamDevice / lowMemory
            |       +--> PowerManager.isPowerSaveMode
            |       +--> PowerManager.getCurrentThermalStatus (API 29+)
            |
            +--> NativeBridge (Java / JNI)
            |       +--> Engine metadata and status
            |       +--> Host CPU capability report
            |       +--> Runtime profile preview
            |       +--> Bounded game-file inspection
            |
            v
    libaot_engine.so (C++20)
            |
            +--> core/Engine
            +--> hardware/HostCpuInfo
            +--> hardware/RuntimeProfile
            +--> loader/GameLoader
            +--> cpu/ArmV7Cpu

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
- This stage does not infer big/little CPU clusters from the logical CPU count.

## Stage 3B — Initial ARMv7-A A32 interpreter slice

- CpuState stores R0-R15 and CPSR. R15 stores the next fetch address internally; supported A32 data-processing instructions read PC as current instruction address + 8.
- The initial reset mode is a user-mode placeholder for isolated interpreter tests. It is not the Vita boot state and does not implement banked registers.
- A32 condition codes, data-processing operations, immediate shifts, and B/BL are implemented as a limited subset.
- Thumb-2, guest memory access, CPU mode banking, exceptions, VFP/NEON, and game execution remain unimplemented.

## Stage 3C — Adaptive device performance profiles

- Android gathers total and available system RAM, low-RAM/low-memory flags, power-save mode, and thermal status when supported.
- Native profile selection combines those signals with the Stage 3A host ABI and online logical CPU count.
- Presets are Automatic, Compatibility, Balanced, Performance, and Battery Saver.
- Safety rules can lower a requested profile during low-memory, power-save, or thermal-pressure conditions.
- The selected preset is saved with Android SharedPreferences.
- The native result is a configuration preview. It does not create threads or apply renderer settings because those systems are not implemented.

## Guest CPU and host CPU are different

The PS Vita guest uses an ARMv7-A 32-bit execution model. Supported guest instructions are decoded and interpreted in C++ on the Android host. Host NEON/ASIMD detection does not implement guest NEON execution.

## Deliberately not implemented

This milestone does not provide complete ARMv7-A emulation, a Vita process, game boot, a Mali renderer, GPU command translation, audio, or a frame scheduler. Render scale, texture-cache budget, frame target, and concurrency are future-runtime recommendations only.
