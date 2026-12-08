# AOT Freedom Emulator

An independently developed Android project focused on **Attack on Titan / A.O.T. Wings of Freedom for PS Vita**, built with Kotlin, Java, and C++20. This repository does not bundle Vita3K source code.

> **Current state: Stage 4A — Testable game-library workflow.** The application can remember one user-selected extracted game folder, re-inspect its metadata on launch, and share diagnostic results. It is not yet capable of booting or playing the game.

## What you can try now

- Select the extracted PS Vita game folder once through the Android system file picker.
- The app saves its Storage Access Framework read permission and the folder URI.
- When the app opens again, it restores the saved folder and repeats the metadata/header inspection.
- Press **RECHECK** to run the inspection manually.
- Press **REMOVE** to forget the saved selection and release the read permission. This does not delete or alter game files.
- Press **SHARE TEST REPORT** to share the inspection result, app version, device/Android version, and current performance profile. The report does not include the saved folder URI.
- Select a different folder through **ADD / CHANGE GAME FOLDER**.

See [docs/TESTING_GUIDE.md](docs/TESTING_GUIDE.md) for a test procedure and failure cases. The GitHub Actions workflow builds a debug APK after pushes to main and publishes the aot-freedom-debug-apk artifact when the build and native tests pass.

## Game folder structure

Select the extracted application root containing:

    <game-root>/
    ├── eboot.bin
    └── sce_sys/
        └── param.sfo

The inspector reads PARAM.SFO (up to 1 MiB) and at most the first 32 bytes of eboot.bin. It validates the SFO structure, an A.O.T. Title ID allowlist, and a limited Vita SELF / ARM ELF32 header prefix. These checks do not authenticate signatures, decrypt retail executables, load modules, or execute game code.

Direct VPK/ZIP import and retail PKG decryption are not implemented. Extract a VPK first, then select the extracted game folder.

## Existing diagnostic systems

- Host CPU ABI/HWCAP profiling.
- Best-effort CPU topology detection from kernel sysfs attributes.
- Adaptive Compatibility, Balanced, Performance, Automatic, and Battery Saver profile preview.
- Event-driven Android thermal-status and Battery Saver monitoring.
- Foreground thermal-exposure duration reporting.
- Sustained Performance Mode capability reporting without automatically enabling it.
- Initial ARMv7-A A32 interpreter subset and synthetic native tests.

**Performance presets are previews only.** No Vita renderer, frame pacer, texture cache, or guest worker pool is connected. The A32 interpreter does not yet boot the game.

## Hardware target

The requested target range is Android ARM64 devices with MediaTek Helio G88 through G100. The app reads runtime system information rather than guessing a chipset model from logical CPU count. Kernel topology attributes may be unavailable on some firmware versions.

## Not implemented yet

- Complete ARMv7-A / Thumb-2 execution, guest memory, MMU, CPU modes, exceptions, and interrupts.
- Vita kernel, sysmodules, NID resolution, executable authentication/decryption/loading, or game boot.
- Vita GPU/Mali graphics translation, audio, input emulation, and save-state support.
- Real renderer settings, worker scheduling, sustained game benchmarks, and verified FPS.
- Direct VPK archive extraction and retail PKG support.
- Verified Android APK build and physical-device execution for this revision.

The native interpreter foundation is intentionally preserved while the app's real-world import, validation, and diagnostic workflow becomes testable.

## Development and verification

See:
- [docs/BUILD.md](docs/BUILD.md)
- [docs/GAME_FORMATS.md](docs/GAME_FORMATS.md)
- [docs/TESTING_GUIDE.md](docs/TESTING_GUIDE.md)
- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)
- [docs/ROADMAP.md](docs/ROADMAP.md)
