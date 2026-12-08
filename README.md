# AOT Freedom Emulator

A new Android application and native-engine project focused on investigating and, over time, emulating the PS Vita release of **A.O.T. Wings of Freedom**.

> **Current state: Stage 1 foundation only.** This repository currently contains an Android shell, a JNI bridge, and a small C++20 native foundation. It does **not** emulate a PS Vita, boot the game, load VPK/PKG files, or implement Vita CPU/GPU/kernel services yet.

## Project principles

- New implementation; no Vita3K source code is copied into this repository.
- Game-specific scope: A.O.T. Wings of Freedom for PS Vita.
- Android UI: Kotlin.
- Native engine: C++20.
- Android/native boundary: JNI.
- Native build: CMake + Android NDK.
- First Android ABI: `arm64-v8a`.
- No game, firmware, keys, updates, DLC, or copyrighted game assets are bundled.

## Stage 1 contents

- Android Gradle application skeleton.
- Landscape startup screen showing truthful engine status.
- JNI bridge to a small native C++20 library.
- CMake Android build configuration.
- Host-side CMake smoke test for the engine foundation.
- Architecture, roadmap, and build notes.

## Build requirements

- JDK 17 or newer supported by the selected Android Gradle Plugin.
- Android SDK Platform 36.
- Android NDK `28.2.13676358`.
- CMake `3.22.1` from Android SDK.
- Gradle wrapper (Gradle `9.8.2`).

Open the repository root in a current Android Studio installation, allow Gradle sync, then build the `app` debug variant. The project does not include local SDK paths; configure `local.properties` through Android Studio or set `ANDROID_HOME`/`ANDROID_SDK_ROOT` in the environment.

For native host smoke tests, see [`docs/BUILD.md`](docs/BUILD.md).

## Important technical limitation

Supporting only one game can reduce the compatibility scope, but it does not remove the need to implement the Vita runtime requirements used by that game. Later stages must identify those requirements from legitimate game metadata, executable analysis, logs, and incremental tests. No compatibility or performance claim should be made until verified on a real device.
