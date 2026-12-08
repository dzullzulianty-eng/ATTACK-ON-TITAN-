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

## Stage 3A — Host CPU capability detection

- [x] Detect the native process architecture/ABI conservatively
- [x] Read online logical CPU count
- [x] Query Linux/Android ARM HWCAP feature flags
- [x] Report AArch64 ASIMD, AES, CRC32, and LSE atomics where available
- [x] Add a bounded advisory worker limit without pinning host CPU affinity
- [x] Expose the capability report in the Android UI through JNI
- [x] Add deterministic synthetic tests for capability decoding
- [ ] Verify the probe on physical Helio G88, G95/G96, and G99/G100 devices

## Stage 3B — PS Vita guest CPU interpreter

- [ ] Define guest ARMv7-A register, CPSR, exception, and memory-access state
- [ ] Implement ARM instruction decode and execution with unit tests
- [ ] Implement Thumb-2 decode and execution with unit tests
- [ ] Add VFP/NEON guest support only after baseline instruction correctness
- [ ] Validate instruction behavior against independent ARM architecture tests

## Later stages

4. Vita memory map, threads, synchronization, and kernel services.
5. Module loading, NID resolution, and game-facing system APIs.
6. Vita GPU command processing and Android Mali renderer integration (Vulkan capability checks with OpenGL ES fallback).
7. Audio and input paths.
8. Game-specific compatibility and diagnostics.
9. Android UX, configuration, save-data handling, and performance profiling.
10. End-to-end testing and release packaging.

A game-specific compatibility target can reduce scope, but it cannot bypass the platform APIs and instructions used by the game.
