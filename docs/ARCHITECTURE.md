# Architecture — Stage 4A

## Runtime layout

    Android Activity (Kotlin)
            |
            +--> User-facing game library
            |       +--> ACTION_OPEN_DOCUMENT_TREE picker
            |       +--> Persistable read URI grant
            |       +--> Saved tree URI in app-private SharedPreferences
            |       +--> Automatic restore and folder re-inspection
            |       +--> Manual recheck / remove selection
            |       +--> Shareable diagnostic text report
            |
            +--> Android system snapshot
            |       +--> ActivityManager.MemoryInfo
            |       +--> isLowRamDevice / lowMemory
            |       +--> PowerManager.isPowerSaveMode
            |       +--> PowerManager.getCurrentThermalStatus (API 29+)
            |       +--> Thermal-status listener (API 29+, foreground only)
            |       +--> ACTION_POWER_SAVE_MODE_CHANGED receiver
            |       +--> isSustainedPerformanceModeSupported (capability only)
            |
            +--> NativeBridge (Java / JNI)
            |       +--> Engine metadata and status
            |       +--> Host CPU capability report
            |       +--> Host CPU topology report
            |       +--> Runtime profile preview
            |       +--> Foreground thermal-session tracker
            |       +--> Bounded game-file inspection
            |
            v
    libaot_engine.so (C++20)
            |
            +--> core/Engine
            +--> hardware/HostCpuInfo
            +--> hardware/HostCpuTopology
            +--> hardware/RuntimeProfile
            +--> hardware/ThermalSession
            +--> loader/GameLoader
            +--> cpu/ArmV7Cpu

## Stage 1 — Android and native foundation

- Android landscape application, C++20 shared library, JNI boundary, Android CMake build, and host-side CMake tests.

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
- The native result is a configuration preview. It does not create threads or apply renderer settings because those systems are not implemented.

## Stage 3D — Best-effort host CPU topology

- Read the online CPU list from sysfs and validate the bounded Linux cpulist format.
- Read per-core cpu_capacity when the kernel exposes it; classify capacity groups only if every online CPU has a valid value.
- Read topology/cluster_id as optional diagnostic information; report it only when complete.
- Use complete capacity data to cap the proposed CPU-intensive worker ceiling to the high-capacity group size.
- On unavailable or partial sysfs data, report unknown and keep the Stage 3C fallback profile. No CPU affinity is changed and no exact SoC/core model is inferred.

## Stage 3E — Event-driven thermal monitoring

- MainActivity registers the Android thermal-status listener on API 29+ while the Activity is started, then removes it in onStop.
- A dynamically registered ACTION_POWER_SAVE_MODE_CHANGED receiver refreshes the profile whenever Battery Saver state changes.
- Returning to the foreground takes a fresh Android system snapshot and starts a new thermal exposure session.
- The native ThermalSessionTracker records total foreground monitoring time and time spent at Android MODERATE-or-worse and SEVERE-or-worse thermal states.
- Durations use SystemClock.elapsedRealtime timestamps. Unknown status values are not counted as thermal exposure; clock rollback and integer overflow are handled safely.
- Sustained Performance Mode support is queried and displayed, but the mode is not automatically enabled.

## Stage 4A — Testable game-library workflow

- MainActivity opens the Android ACTION_OPEN_DOCUMENT_TREE picker and accepts only a read grant that can be persisted.
- The selected folder URI is stored in app-private SharedPreferences after takePersistableUriPermission succeeds.
- When the Activity starts, the app verifies that the persisted read grant still exists, restores the selected folder, and re-inspects its expected files.
- RECHECK repeats the inspection; ADD / CHANGE selects a replacement; REMOVE clears the app's selection and releases its read grant without deleting game files.
- A folder is retained even if its content validation fails so the same failure can be reproduced.
- SHARE TEST REPORT passes a text-only summary to Android's share sheet. It includes app/device version, the inspection output, and current performance profile, but not the saved URI or storage path.
- The native inspection still reads only PARAM.SFO and the first 32 bytes of eboot.bin. It does not execute the game.

## Guest CPU and host CPU are different

The PS Vita guest uses an ARMv7-A 32-bit execution model. Supported guest instructions are decoded and interpreted in C++ on the Android host. Host NEON/ASIMD detection does not implement guest NEON execution.

## Deliberately not implemented

This milestone does not provide complete ARMv7-A emulation, a Vita process, game boot, a Mali renderer, GPU command translation, audio, or a frame scheduler. Render scale, texture-cache budget, frame target, background concurrency, and CPU-intensive worker ceiling are future-runtime recommendations only. Android APK creation is automated by GitHub Actions, but the workflow and physical-device installation still need a successful run and device verification.
