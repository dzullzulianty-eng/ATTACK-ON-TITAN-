# AOT Freedom Emulator

A new Android application and native-engine project focused on one PS Vita title: **Attack on Titan / A.O.T. Wings of Freedom**. The implementation is independently developed in Kotlin, Java, and C++20; this repository does not bundle Vita3K source code.

> **Current state: Stage 3C — adaptive device performance profiles.** The project has a limited A32 interpreter foundation and a profile selector based on Android runtime device conditions. It does not yet boot or emulate the game.

## Implemented

- Android landscape application and Java JNI bridge.
- C++20 native engine and Android/host CMake integration.
- Bounded PSF/PARAM.SFO metadata inspection and AOT regional Title ID allowlist.
- Android Storage Access Framework selection of an extracted game folder.
- Host CPU ABI/HWCAP profiling for Android ARM64 devices.
- Initial ARMv7-A A32 interpreter: register state, CPSR N/Z/C/V, condition evaluation, data-processing subset, immediate shifts, and B/BL.
- Adaptive performance profile selector for Automatic, Compatibility, Balanced, Performance, and Battery Saver.
- Runtime signals: process architecture, online logical CPUs, total/available RAM, Android low-memory and low-RAM flags, power-save state, and thermal status where Android exposes it.
- Native tests for the game loader, host CPU profile, A32 interpreter, and performance profile selection.

## Device profile presets

| Preset | Planned render scale | Planned texture cache | Advisory background jobs | Planned frame target |
|---|---:|---:|---:|---:|
| Compatibility | 50% | 64 MiB | 1 | 30 FPS |
| Balanced | 75% | 128 MiB | 2 | 30 FPS |
| Performance | 100% | 192 MiB | 3 | 30 FPS |
| Battery Saver | 50% | 64 MiB | 1 | 20 FPS |

Automatic selects a conservative profile from current system memory, CPU ABI/core-count, power-save, and thermal signals. Safety overrides can reduce an explicitly selected profile. The selected preset is saved in Android preferences.

**These values are a configuration preview only.** There is no Vita renderer, frame pacer, texture cache, or parallel worker pool connected yet. The current interpreter still does not execute the game.

## Hardware target

The host target includes Android ARM64 devices across the requested MediaTek Helio G88 through G100 range. The selector uses runtime system signals instead of hard-coded SoC marketing names. It does not claim to distinguish every Mali model or measure sustained CPU/GPU throughput.

The Vita ARMv7-A CPU is the **guest** being emulated. The Android ARM64 CPU is the **host** that executes the emulator.

## Not implemented yet

- Thumb-2, guest load/store, memory translation/MMU, CPU modes, SPSR, exceptions, and interrupts.
- VFP/NEON guest instruction execution, complete ARMv7-A coverage, or ARM64 JIT.
- Per-core big.LITTLE topology, exact Helio SKU matching, sustained performance benchmarking, and thermal listener-based live profile updates.
- Applying resolution, texture-cache, frame-pacing, or concurrency recommendations to a real Vita renderer/runtime.
- Vita kernel, sysmodules, NID resolution, executable authentication/decryption/loading, or game boot.
- Vita GPU/Mali graphics translation, audio, or input emulation.
- Verified Android APK build and physical-device execution.

## Game folder inspection

The inspector reads only sce_sys/param.sfo and the first 32 bytes of eboot.bin. It does not copy or modify the selected game directory. To inspect a VPK, extract it with a file manager and select the extracted application directory containing eboot.bin and sce_sys/param.sfo.

See docs/ARCHITECTURE.md, docs/CPU_INTERPRETER.md, docs/HOST_CPU_PROFILING.md, docs/DEVICE_PERFORMANCE_PROFILES.md, and docs/ROADMAP.md.
