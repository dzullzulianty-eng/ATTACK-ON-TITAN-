# AOT Freedom Emulator

A new Android application and native-engine project focused on one PS Vita title: **Attack on Titan / A.O.T. Wings of Freedom**. The implementation is independently developed in Kotlin, Java, and C++20; this repository does not bundle Vita3K source code.

> **Current state: Stage 3E — event-driven thermal monitoring.** The project has a limited A32 interpreter foundation, adaptive device profile selector, optional kernel-reported CPU capacity diagnostics, and foreground thermal exposure monitoring. It does not yet boot or emulate the game.

## Implemented

- Android landscape application and Java JNI bridge.
- C++20 native engine and Android/host CMake integration.
- Bounded PSF/PARAM.SFO metadata inspection and AOT regional Title ID allowlist.
- Android Storage Access Framework selection of an extracted game folder.
- Host CPU ABI/HWCAP profiling for Android ARM64 devices.
- Initial ARMv7-A A32 interpreter: register state, CPSR N/Z/C/V, condition evaluation, data-processing subset, immediate shifts, and B/BL.
- Adaptive performance profile selector for Automatic, Compatibility, Balanced, Performance, and Battery Saver.
- Runtime signals: process architecture, online logical CPUs, total/available RAM, Android low-memory and low-RAM flags, power-save state, and thermal status where Android exposes it.
- Best-effort CPU topology probing using the online CPU list, per-core cpu_capacity, and optional topology/cluster_id attributes.
- Topology-aware advisory CPU-intensive worker ceiling when complete per-core capacity data is available.
- Foreground event-driven thermal-status monitoring on Android API 29+, plus Battery Saver change notifications.
- Native foreground thermal-exposure tracking for MODERATE-or-worse and SEVERE-or-worse status durations.
- Sustained Performance Mode capability reporting without automatically enabling the mode.
- Native tests for the game loader, host CPU profile, A32 interpreter, performance profile selection, CPU topology, and thermal-session accounting.

## Device profile presets

| Preset | Planned render scale | Planned texture cache | Advisory background jobs | CPU-intensive worker ceiling before topology cap | Planned frame target |
|---|---:|---:|---:|---:|---:|
| Compatibility | 50% | 64 MiB | 1 | 1 | 30 FPS |
| Balanced | 75% | 128 MiB | 2 | 2 | 30 FPS |
| Performance | 100% | 192 MiB | 3 | 3 | 30 FPS |
| Battery Saver | 50% | 64 MiB | 1 | 1 | 20 FPS |

The profile refreshes after foreground start, thermal-status changes, Battery Saver changes, or manual Apply. Complete heterogeneous CPU capacity data may lower the proposed CPU-intensive worker ceiling. Missing or partial topology data preserves the existing fallback.

**These values are a configuration preview only.** There is no Vita renderer, frame pacer, texture cache, or parallel worker pool connected yet. The current interpreter still does not execute the game.

## Thermal monitoring

Android API 29+ thermal callbacks and the Battery Saver broadcast update the profile while the dashboard is foregrounded. The native monitor records the duration of Android-reported moderate/severe thermal states during that foreground session.

This is framework status exposure only, not degrees Celsius, CPU/GPU clock speed, utilization, frame time, FPS, or benchmark throughput. Sustained Performance Mode support is reported, but the app does not request that mode until a real rendering workload can be measured safely.

## Hardware target

The host target includes Android ARM64 devices across the requested MediaTek Helio G88 through G100 range. The selector uses runtime system signals instead of hard-coded SoC marketing names. CPU topology is reported only when the device kernel exposes the required sysfs attributes. The project does not claim to distinguish every Mali model or measure sustained CPU/GPU throughput.

The Vita ARMv7-A CPU is the **guest** being emulated. The Android ARM64 CPU is the **host** that executes the emulator.

## Not implemented yet

- Thumb-2, guest load/store, memory translation/MMU, CPU modes, SPSR, exceptions, and interrupts.
- VFP/NEON guest instruction execution, complete ARMv7-A coverage, or ARM64 JIT.
- CPU affinity scheduling, sustained performance benchmarking, and live frame-time measurement.
- Applying resolution, texture-cache, frame-pacing, or concurrency recommendations to a real Vita renderer/runtime.
- Vita kernel, sysmodules, NID resolution, executable authentication/decryption/loading, or game boot.
- Vita GPU/Mali graphics translation, audio, or input emulation.
- Verified Android APK build and physical-device execution.

## Game folder inspection

The inspector reads only sce_sys/param.sfo and the first 32 bytes of eboot.bin. It does not copy or modify the selected game directory. To inspect a VPK, extract it with a file manager and select the extracted application directory containing eboot.bin and sce_sys/param.sfo.

See docs/ARCHITECTURE.md, docs/CPU_INTERPRETER.md, docs/HOST_CPU_PROFILING.md, docs/DEVICE_PERFORMANCE_PROFILES.md, docs/THERMAL_MONITORING.md, and docs/ROADMAP.md.
