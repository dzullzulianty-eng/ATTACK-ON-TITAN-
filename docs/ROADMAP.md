# Development roadmap

## Stage 1 — Android + native foundation

- [x] Android Gradle project skeleton
- [x] Kotlin startup screen
- [x] Java JNI bridge
- [x] C++20 native engine library
- [x] Android CMake configuration
- [x] Host CMake smoke test
- [ ] Android SDK/NDK build verified on a configured Android build host
- [ ] Install and launch verified on a physical Android device

## Stage 2 — Game research and executable loading specification

- Identify the exact PS Vita region/title ID and executable layout.
- Document the required file formats and metadata without bundling copyrighted files.
- Define loader boundaries and test fixtures built from self-authored synthetic data.
- Do not attempt to boot game code until the loader and required security/system assumptions are understood.

## Later stages

3. CPU architecture and execution model.
4. Memory map, threads, synchronization, and kernel services.
5. Module loading and game-facing system APIs.
6. Vita GPU command processing and Android renderer integration.
7. Audio and input paths.
8. Game-specific compatibility and diagnostics.
9. Android UX, configuration, save-data handling, and performance.
10. End-to-end testing and release packaging.

A game-specific compatibility target can reduce scope, but cannot bypass the platform APIs used by the game.
