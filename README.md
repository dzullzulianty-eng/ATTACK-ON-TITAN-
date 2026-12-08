# AOT Freedom Emulator

A new Android application and native-engine project focused on a single PS Vita game: **Attack on Titan / A.O.T. Wings of Freedom**. The repository starts with an independently written Android + C++20 foundation; it does not bundle Vita3K source code.

> **Current state: Stage 2 — metadata inspection only.** The app can inspect a user-selected, already extracted game folder. It does not yet boot or emulate the game.

## Implemented

- Android landscape application (Kotlin / Java).
- C++20 native library connected through JNI.
- CMake Android build and host-side native tests.
- Android Storage Access Framework folder picker.
- Bounded parser for `sce_sys/param.sfo`.
- AOT-only regional Title ID allowlist.
- Recognition of PS Vita SELF (`SCE\0`) and little-endian ARM ELF32 header prefixes.
- Tests for valid metadata, Title ID filtering, malformed SFO input, and executable headers.

## Not implemented yet

- Direct VPK/ZIP or retail PKG archive loading.
- SELF signature authentication, decryption, or executable section loading.
- PS Vita CPU, GPU, kernel, audio, or game execution.
- Android APK/device verification.

The folder inspector reads only `sce_sys/param.sfo` and the first 32 bytes of `eboot.bin`. It does not copy or modify the selected game directory. To inspect a VPK, extract it with a file manager and select the extracted application directory which contains `eboot.bin` and `sce_sys/param.sfo`.

## Build requirements

- JDK 17
- Android SDK Platform 36
- Android Gradle Plugin 9.6.0 with Gradle 9.8.2
- Android NDK `28.2.13676358`
- CMake `3.22.1` from Android SDK

Open the repository root in Android Studio and build `app` > `assembleDebug`, or run `./gradlew :app:assembleDebug`. The debug APK output path is `app/build/outputs/apk/debug/app-debug.apk`.

For architecture, supported game IDs, format handling, and limitations, see [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md), [`docs/GAME_FORMATS.md`](docs/GAME_FORMATS.md), and [`docs/ROADMAP.md`](docs/ROADMAP.md).
