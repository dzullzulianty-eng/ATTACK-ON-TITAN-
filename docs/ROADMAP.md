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

## Stage 2 — AOT game metadata loader

- [x] Audit and preserve Stage 1 architecture
- [x] Parse bounded PSF/PARAM.SFO metadata
- [x] Check AOT regional Title ID allowlist
- [x] Recognize Vita SELF and ARM ELF32 header prefixes
- [x] Select an extracted game folder through Android SAF
- [x] Pass bounded file bytes across JNI for native inspection
- [x] Add synthetic native tests for valid and malformed input
- [ ] Direct VPK/ZIP archive indexing and extraction
- [ ] Retail PKG metadata/decryption support
- [ ] SELF authentication/decryption and executable loading
- [ ] Verify against a legitimate user-provided game dump on device

## Next stages

3. CPU architecture and execution model.
4. Memory map, threads, synchronization, and kernel services.
5. Module loading and game-facing system APIs.
6. Vita GPU command processing and Android renderer integration.
7. Audio and input paths.
8. Game-specific compatibility and diagnostics.
9. Android UX, configuration, save-data handling, and performance.
10. End-to-end testing and release packaging.

A game-specific compatibility target can reduce scope, but cannot bypass the platform APIs used by the game.
