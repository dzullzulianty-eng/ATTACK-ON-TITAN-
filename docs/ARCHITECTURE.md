# Architecture — Stage 3A

## Runtime layout

    Android Activity (Kotlin)
            |
            +--> NativeBridge (Java / JNI)
            |       |
            |       +--> Engine metadata and status
            |       +--> Host CPU capability report
            |       +--> Bounded game-file inspection
            |
            v
    libaot_engine.so (C++20)
            |
            +--> core/Engine
            |
            +--> hardware/HostCpuInfo
            |       +--> process ABI / architecture
            |       +--> online logical CPU count
            |       +--> Linux/Android AT_HWCAP flags
            |       +--> conservative capability report
            |
            +--> loader/GameLoader
                    +--> bounded PSF/PARAM.SFO parser
                    +--> AOT Title ID allowlist
                    +--> SELF / ARM ELF32 header-prefix recognition

## Stage 1 — Android and native foundation

- Android landscape application, C++20 shared library, JNI boundary, Android CMake build, and host-side CMake tests.
- The Android SDK/NDK APK build and physical-device launch remain unverified.

## Stage 2 — Game metadata inspector

- The Android Storage Access Framework selects an already extracted game folder.
- The app reads bounded sce_sys/param.sfo data and the first bytes of eboot.bin.
- The native loader validates PSF metadata, checks the configured AOT regional Title IDs, and recognizes limited SELF/ARM ELF32 header prefixes.
- These checks do not authenticate, decrypt, load, or execute a Vita executable.

## Stage 3A — Host CPU capability detection

- The host architecture is determined from the native process ABI at compile time.
- Online logical CPU count is read from the OS.
- On Linux/Android ARM processes, getauxval(AT_HWCAP) is used to inspect available ARM instruction features.
- AArch64 ASIMD, AES, CRC32, and LSE atomic capabilities are reported only when the OS exposes the corresponding flags.
- A future guest worker limit is calculated as an advisory upper bound of one to four workers. The app does not create those workers in this stage and does not pin threads to presumed big or little CPU cores.
- The UI displays the probe report through JNI.

## Guest CPU and host CPU are different

The target Vita processor is the four-core ARM Cortex-A9 generation, which requires a 32-bit ARMv7-A guest execution model. Android Helio devices use a 64-bit ARM host process. The future interpreter must decode and emulate guest instructions; it must never execute Vita ARMv7 code as if it were native host code.

Host NEON/ASIMD is a possible optimization for emulator implementation routines. It does not mean that guest NEON instructions are already emulated.

## Deliberately not implemented

There is no Vita CPU interpreter/JIT, guest memory map, kernel, sysmodule support, executable loader, GPU command processor, shader translator, audio path, or game execution yet. Mali GPU detection/rendering is kept separate from CPU capability profiling and will be addressed in the graphics stages.
