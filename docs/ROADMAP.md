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

- [x] Detect native process architecture/ABI conservatively
- [x] Read online logical CPU count
- [x] Query Linux/Android ARM HWCAP feature flags
- [x] Report AArch64 ASIMD, AES, CRC32, and LSE atomics where available
- [x] Expose host profile through JNI
- [x] Add deterministic capability decoding tests
- [ ] Verify the probe on physical Helio G88, G95/G96, and G99/G100 devices

## Stage 3B — ARMv7-A guest CPU interpreter

- [x] Define R0-R15 state and initial CPSR N/Z/C/V handling
- [x] Implement A32 condition evaluation and instruction fetch boundary
- [x] Implement initial A32 data-processing operation family
- [x] Implement immediate and immediate-shift operand decoding
- [x] Implement B/BL control flow and PC/LR behavior
- [x] Add tests for flags, shifter behavior, branches, PC behavior, and unsupported input
- [ ] Implement Thumb-2 decode and execution
- [ ] Implement guest load/store, memory alignment, and memory-access faults
- [ ] Implement banked registers, privileged modes, SPSR, exceptions, and interrupts
- [ ] Add VFP and NEON guest execution
- [ ] Validate the full interpreter against independent ARM architecture tests

## Stage 3C — Adaptive Helio-class device profiles

- [x] Read current system RAM and Android low-memory signals
- [x] Read Android power-save mode
- [x] Read thermal status on API 29+ with unknown fallback on older versions
- [x] Add Automatic, Compatibility, Balanced, Performance, and Battery Saver presets
- [x] Add memory, CPU capability, power-save, and thermal safety overrides
- [x] Save the user's selected preset in Android preferences
- [x] Add native tests for preset selection and safety fallbacks
- [ ] Verify automatic profiles and stability on physical Helio G88, G95/G96, and G99/G100
- [ ] Connect render scale, texture cache, frame pacing, and task concurrency when those runtime systems exist

## Stage 3D — Best-effort host CPU topology

- [x] Parse the bounded online CPU list from Linux/Android sysfs
- [x] Read per-core cpu_capacity without assuming fixed CPU numbering
- [x] Read optional cluster_id topology attributes
- [x] Classify high/lower relative capacity only when all online CPU capacity values are present
- [x] Add conservative fallback for missing, partial, malformed, or inaccessible sysfs data
- [x] Add a topology-aware advisory CPU-intensive worker ceiling without changing CPU affinity
- [x] Display CPU capacity and cluster diagnostics in the Android dashboard
- [x] Add synthetic tests for parser, capacity groups, cluster IDs, and fallback
- [ ] Verify sysfs visibility and topology output on physical Helio G88, G95/G96, and G99/G100 devices
- [ ] Calibrate worker concurrency from sustained workloads and frame-time measurements

## Stage 3E — Event-driven thermal and sustained-mode diagnostics

- [x] Register Android API 29+ thermal-status listener while the Activity is foregrounded
- [x] Remove the listener when the Activity stops
- [x] Refresh the selected device profile on thermal-status changes
- [x] Refresh the selected device profile on Battery Saver broadcasts
- [x] Refresh profile and start a new thermal exposure session when foregrounded
- [x] Track total, MODERATE-or-worse, and SEVERE-or-worse foreground exposure durations
- [x] Use elapsed-realtime timestamps with clock rollback and overflow safeguards
- [x] Detect and report Sustained Performance Mode capability without enabling it
- [x] Add native tests for exposure accounting and sustained-mode report semantics
- [ ] Verify Android listener and broadcast lifecycle on physical Helio G88, G95/G96, and G99/G100 devices
- [ ] Measure actual game frame times and sustained performance after a renderer and workload exist

## Stage 4A — Testable game-library workflow

- [x] Persist the user-selected extracted game folder URI after Android grants persistable read access
- [x] Restore and re-inspect the saved folder when the Activity returns to the foreground
- [x] Detect missing persisted permission and ask the user to select the folder again
- [x] Display the selected folder name and native inspection result
- [x] Add a manual recheck action
- [x] Add a remove action that releases the saved read grant but never deletes game files
- [x] Keep a selected folder even when its metadata/header check fails so the failure can be reproduced
- [x] Share a diagnostic text report with app version, device/Android version, inspection output, and performance profile; do not include the saved URI
- [ ] Verify folder persistence, recheck, remove, and report sharing on physical Android 8–15 devices
- [ ] Verify behavior with local and removable-storage Documents providers
- [ ] Add direct VPK archive import and extraction in a later, separate milestone

## Later stages

4B. Vita memory map, MMU, threads, synchronization, and kernel services.
5. Module loading, NID resolution, and game-facing system APIs.
6. Vita GPU command processing and Android Mali renderer integration.
7. Audio and input paths.
8. Game-specific compatibility and diagnostics.
9. Android UX, save-data handling, sustained-performance profiling, and thermal adaptation.
10. End-to-end testing and release packaging.

This roadmap tracks infrastructure milestones. A game-specific compatibility target cannot bypass the actual instructions and platform APIs required by the game.
