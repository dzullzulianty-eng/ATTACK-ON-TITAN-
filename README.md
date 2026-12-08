# AOT Freedom Emulator

A new Android application and native-engine project focused on one PS Vita title: **Attack on Titan / A.O.T. Wings of Freedom**. The implementation is being developed independently in Kotlin, Java, and C++20; it does not bundle Vita3K source code.

> **Current state: Stage 3A — host CPU capability detection.** Stage 2 game-folder metadata inspection remains available. The project does not yet boot or emulate the game.

## Implemented

- Android landscape application and Java JNI bridge.
- C++20 native engine and Android CMake integration.
- Bounded parser for sce_sys/param.sfo and PS Vita executable-header prefix recognition.
- AOT regional Title ID allowlist and Android Storage Access Framework folder selection.
- Host CPU process-ABI detection, online logical CPU count, and Linux/Android AT_HWCAP feature probing.
- Runtime reporting for ARM NEON/ASIMD, AES, CRC32, and LSE atomics when the OS reports them.
- A conservative worker limit for a future four-core Vita guest CPU model; no physical CPU affinity is forced.
- Synthetic host tests for metadata loading and host CPU capability interpretation.

## Not implemented yet

- PS Vita ARMv7-A CPU interpreter, Thumb-2/VFP/NEON guest execution, or ARM64 JIT.
- Vita memory map, kernel services, module loading, or system APIs.
- Vita GPU emulation, Mali graphics translation, Vulkan/OpenGL renderer, or audio emulation.
- SELF authentication/decryption, executable loading, or actual game boot.
- Direct VPK/ZIP or retail PKG import.
- Verified Android APK build and physical-device execution.

## Hardware target

The host target includes Android ARM64 devices across the requested MediaTek Helio G88 through G100 range. Runtime optimizations will be selected from observed CPU capabilities rather than guessed from a marketing model string. Mali GPU capability and rendering are a separate subsystem; Stage 3A does not claim to detect or emulate the Vita GPU.

The four-core ARMv7-A CPU inside the Vita is the **guest** being emulated. The ARM64 CPU in an Android Helio device is the **host** that will execute the emulator.

## Game folder inspection

The inspector reads only sce_sys/param.sfo and the first 32 bytes of eboot.bin. It does not copy or modify the selected game directory. To inspect a VPK, extract it with a file manager and select the extracted application directory containing eboot.bin and sce_sys/param.sfo.

See architecture, host CPU profiling, game formats, and roadmap documentation in the docs folder.
