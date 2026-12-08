# Build and test

## Android build

1. Install JDK 17+, Android SDK Platform 36, NDK `28.2.13676358`, and CMake `3.22.1`.
2. Open the repository root in Android Studio.
3. Let Gradle sync and install any requested SDK components.
4. Build `app` > `Tasks` > `build` > `assembleDebug`, or run `./gradlew :app:assembleDebug`.
5. The debug APK is produced at `app/build/outputs/apk/debug/app-debug.apk`.

The Android app currently packages only the `arm64-v8a` native library. Stage 2 uses the Storage Access Framework to inspect the selected extracted application folder. Select the folder which directly contains `eboot.bin` and `sce_sys/param.sfo`.

## Host native tests

The root CMake project does not need an Android SDK because it compiles only the platform-independent core:

```bash
cmake -S . -B build/native-tests -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-tests --parallel
ctest --test-dir build/native-tests --output-on-failure
```

The test suite contains an engine foundation smoke test and a synthetic game-loader test. No copyrighted game dump is required.

## Current limitations

- Android APK build and physical-device launch have not yet been verified in this environment.
- Direct VPK/ZIP and retail PKG import are not implemented; extract a VPK before selecting its application folder.
- The loader checks `PARAM.SFO` and executable header bytes only. It does not decrypt, authenticate, or execute the game.

## Troubleshooting

- If Gradle cannot locate the SDK, set `ANDROID_HOME` or create a local `local.properties` using Android Studio.
- If CMake is missing, install the SDK side-by-side CMake version `3.22.1`.
- If the NDK version is missing, install `28.2.13676358` via SDK Manager.
- `UnsatisfiedLinkError` indicates that the native shared library was not packaged or loaded; verify the Android ABI and CMake build output.
- If the folder inspection reports missing files, select the extracted application root containing both `eboot.bin` and `sce_sys/param.sfo`.
