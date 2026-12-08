# Build and test

## Android build

1. Install JDK 17+, Android SDK Platform 36, Android NDK 28.2.13676358, and CMake 3.22.1.
2. Open the repository root in Android Studio.
3. Let Gradle sync and install any requested SDK components.
4. Build app > Tasks > build > assembleDebug, or run ./gradlew :app:assembleDebug.
5. The debug APK is normally produced at app/build/outputs/apk/debug/app-debug.apk.

The Android app currently packages only arm64-v8a. Stage 3C reads Android memory and power/thermal signals; Stage 3D optionally reads per-core capacity and cluster topology from sysfs. These results are diagnostic/advisory and do not yet apply runtime graphics or CPU scheduling settings.

## Host native tests

The root CMake project can be compiled without the Android SDK:

    cmake -S . -B build/native-tests -DCMAKE_BUILD_TYPE=Release
    cmake --build build/native-tests --parallel
    ctest --test-dir build/native-tests --output-on-failure

The native test suite includes:
- Engine foundation/status smoke test.
- Synthetic PSF/PARAM.SFO and executable-header loader test.
- Host CPU HWCAP profile and conservative-fallback test.
- ARMv7-A A32 interpreter test for state, arithmetic/logical operations, condition flags, shifts, branches, PC behavior, and safe rejection.
- Runtime profile test for all presets, memory pressure, Android power-save mode, thermal overrides, host capability requirements, and safe fallbacks.
- Host CPU topology test for Linux cpulist parsing, capacity groups, optional cluster IDs, incomplete sysfs data, and advisory worker limits.

No copyrighted game dump is needed for these tests.

## Current limitations

- Android APK build and physical-device launch have not yet been verified.
- Host tests do not prove Android runtime compatibility on Helio devices.
- The Android kernel may hide cpu_capacity or cluster_id; the app reports unknown topology in that case and keeps safe preset behavior.
- Performance profile outputs are recommendations only until the renderer, cache, frame pacer, and worker pool exist.
- Automatic profile selection has not been calibrated on real Helio G88, G95/G96, or G99/G100 devices.
- The A32 interpreter implements only the instruction subset documented in CPU_INTERPRETER.md.
- Thumb-2, guest data load/store, memory mapping/MMU, CPU modes, exceptions, VFP/NEON, JIT, Vita kernel, GPU, audio, and actual game execution are not implemented.
- Direct VPK/ZIP and retail PKG import are not implemented.
- The Stage 2 loader checks metadata and executable header prefixes only; it does not decrypt, authenticate, or execute the game.

## Troubleshooting

- If Gradle cannot locate the SDK, set ANDROID_HOME or create a local local.properties using Android Studio.
- If CMake is missing, install SDK side-by-side CMake version 3.22.1.
- If the NDK version is missing, install 28.2.13676358 via SDK Manager.
- UnsatisfiedLinkError indicates that the native shared library was not packaged or loaded; verify the Android ABI and CMake build output.
- If folder inspection reports missing files, select the extracted application root containing both eboot.bin and sce_sys/param.sfo.
