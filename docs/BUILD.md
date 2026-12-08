# Build and test

## Android build

1. Install JDK 17+, Android SDK Platform 36, Android NDK 28.2.13676358, and CMake 3.22.1.
2. Open the repository root in Android Studio.
3. Let Gradle sync and install any requested SDK components.
4. Build app > Tasks > build > assembleDebug, or run ./gradlew :app:assembleDebug.
5. The debug APK is normally produced at app/build/outputs/apk/debug/app-debug.apk.

The Android app currently packages only the arm64-v8a native library. On launch, Stage 3A queries the host process ABI, online CPU count, and ARM HWCAP feature flags when available. The report is diagnostic only; it does not run a Vita CPU core.

## Host native tests

The root CMake project can be compiled without the Android SDK because it tests the platform-independent metadata and capability-profile logic:

    cmake -S . -B build/native-tests -DCMAKE_BUILD_TYPE=Release
    cmake --build build/native-tests --parallel
    ctest --test-dir build/native-tests --output-on-failure

The test suite includes:
- Engine status/foundation smoke test.
- Synthetic PSF/PARAM.SFO and executable-header loader test.
- Host CPU profile test covering AArch64 HWCAP bits, ARM32 NEON interpretation, non-ARM hosts, conservative fallback, and worker-limit bounds.

No copyrighted game dump is needed for these tests.

## Current limitations

- Android APK build and physical-device launch have not yet been verified.
- Native host tests do not prove that the Android application builds or runs on a Helio phone.
- Stage 3A does not identify an exact Helio SKU, measure per-core big.LITTLE clusters, pin threads, or benchmark sustained performance.
- CPU interpretation/JIT, Vita GPU/Mali translation, audio, and game execution are not implemented.
- Direct VPK/ZIP and retail PKG import are not implemented; extract a VPK before selecting the application folder.
- The loader checks PARAM.SFO and executable header bytes only. It does not decrypt, authenticate, or execute the game.

## Troubleshooting

- If Gradle cannot locate the SDK, set ANDROID_HOME or create a local.properties using Android Studio.
- If CMake is missing, install SDK side-by-side CMake version 3.22.1.
- If the NDK version is missing, install 28.2.13676358 via SDK Manager.
- UnsatisfiedLinkError indicates that the native shared library was not packaged or loaded; verify the Android ABI and CMake build output.
- If folder inspection reports missing files, select the extracted application root containing both eboot.bin and sce_sys/param.sfo.
