# Build and test

## Android build

1. Install JDK 17+, Gradle Wrapper 9.8.2 (the repository wrapper), Android Gradle Plugin 9.5.3, Android SDK Platform 36, SDK Build Tools 36.0.0, Android NDK 28.2.13676358, and CMake 3.22.1.
2. Open the repository root in Android Studio.
3. Let Gradle sync and install any requested SDK components.
4. Build app > Tasks > build > assembleDebug, or run ./gradlew :app:assembleDebug.
5. The debug APK is normally produced at app/build/outputs/apk/debug/app-debug.apk.

The Android app currently packages only arm64-v8a. Stage 4A adds a persistent, single-folder game-library workflow using the Storage Access Framework. The saved folder URI and read permission are restored when the app returns to the foreground. No game files are copied or changed.

## GitHub Actions APK build

The workflow at .github/workflows/android-debug-apk.yml runs native CMake/CTest first, then builds the arm64-v8a debug APK with JDK 17, AGP 9.5.3, Gradle 9.8.2, SDK Platform 36 / Build Tools 36.0.0, NDK 28.2.13676358, and CMake 3.22.1. It runs automatically on pushes to main and can also be started manually from the GitHub Actions tab.

When the workflow succeeds, download the artifact named aot-freedom-debug-apk. The artifact is retained for 14 days. A failed workflow does not publish an APK; inspect its native-test or Gradle build logs before installing anything.

## Host native tests

The root CMake project can be compiled without the Android SDK:

    cmake -S . -B build/native-tests -DCMAKE_BUILD_TYPE=Release
    cmake --build build/native-tests --parallel
    ctest --test-dir build/native-tests --output-on-failure

The native test suite includes:
- Engine foundation/status smoke test.
- Synthetic PSF/PARAM.SFO and executable-header loader test.
- Host CPU HWCAP profile and conservative-fallback test.
- ARMv7-A A32 interpreter test.
- Runtime profile test for presets, memory pressure, power-save mode, thermal overrides, topology, and Sustained Performance Mode support reporting.
- Host CPU topology test for Linux cpulist parsing, capacity groups, optional cluster IDs, incomplete sysfs data, and advisory worker limits.
- Thermal session test for interval accounting, thermal thresholds, unknown values, clock rollback, formatting, and overflow safety.

## Stage 4A manual Android test

Follow the full procedure in docs/TESTING_GUIDE.md. At minimum, verify:
- A selected folder remains selected after force-stopping and reopening the app.
- The recheck button re-reads the selected directory.
- An invalid folder remains selected and shows a reproducible inspection error.
- Removing a folder clears the app's saved selection but leaves the original files untouched.
- Sharing a report does not expose the saved content URI.

## Current limitations

- Android APK build and physical-device launch for this revision have not yet been verified.
- Host tests do not prove Android SAF persistence or Documents-provider behavior on Helio devices.
- Android 11 and later restrict selection of certain storage roots, including the Download root and Android/data or Android/obb trees.
- Persistable URI access does not survive the underlying document/folder being moved or deleted; the user must select it again.
- The Stage 2 loader checks metadata and executable header prefixes only; it does not decrypt, authenticate, or execute the game.
- Performance profile outputs are recommendations only until a renderer, cache, frame pacer, and worker pool exist.
- The A32 interpreter implements only the instruction subset documented in CPU_INTERPRETER.md.
- Thumb-2, guest data load/store, memory mapping/MMU, CPU modes, exceptions, VFP/NEON, JIT, Vita kernel, GPU, audio, and actual game execution are not implemented.
- Direct VPK/ZIP and retail PKG import are not implemented.

## Troubleshooting

- If Gradle cannot locate the SDK, set ANDROID_HOME or create a local local.properties using Android Studio.
- If CMake is missing, install SDK side-by-side CMake version 3.22.1.
- If the NDK version is missing, install 28.2.13676358 via SDK Manager.
- UnsatisfiedLinkError indicates that the native shared library was not packaged or loaded; verify the Android ABI and CMake build output.
- If the game folder cannot be restored, select it again through the system picker. The underlying Documents provider may have moved, deleted, or revoked access to the location.
