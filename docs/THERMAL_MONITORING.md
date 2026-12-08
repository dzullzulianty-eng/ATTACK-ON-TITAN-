# Thermal monitoring and sustained performance — Stage 3E

## Scope

Stage 3E adds event-driven Android thermal and power-save monitoring to the existing Stage 3C/3D profile preview. It does not implement a Vita runtime worker pool or a performance benchmark.

## Android event sources

- Android API 29+ PowerManager.addThermalStatusListener reports when the framework thermal status changes. The listener is registered while MainActivity is in the foreground and removed when it stops.
- PowerManager.ACTION_POWER_SAVE_MODE_CHANGED causes the profile to be recalculated when Battery Saver changes. The dynamic receiver is registered only while MainActivity is started and is unregistered in onStop.
- Returning to the foreground triggers a fresh system snapshot and starts a new foreground exposure session.
- Thermal listener support is unavailable below API 29. The app keeps thermal status as unknown on those versions; power-save mode events and foreground refreshes still work.

No periodic polling or background service is used.

## Thermal exposure accounting

The native ThermalSessionTracker receives Android thermal status and SystemClock.elapsedRealtime() timestamps from the foreground Activity. It records:

- Total time observed in the foreground session.
- Time spent at Android thermal status MODERATE or worse (status >= 2).
- Time spent at Android thermal status SEVERE or worse (status >= 3).

Status changes are event-driven. Durations are accumulated using Android's monotonic elapsed-realtime clock. Unknown or invalid status values are not counted as throttling exposure. Clock rollback and integer overflow are handled conservatively.

The monitoring session resets when MainActivity starts again. When the Activity stops, the latest state is recorded and Android listeners are unregistered. The app does not claim to track thermal exposure while it is in the background.

These counters represent Android framework thermal-status exposure, not physical battery/SoC temperature in degrees, CPU frequency, GPU frequency, frame time, FPS, or benchmark throughput. OEM thermal policies may also differ.

## Sustained Performance Mode capability

Android API 24+ exposes PowerManager.isSustainedPerformanceModeSupported(). Stage 3E reads and caches this device capability and displays it in the profile report.

The app does not call Window.setSustainedPerformanceMode(true). This project currently has no actual game rendering workload or stable frame-time measurement, so requesting sustained mode now would be premature. Future integration must benchmark the real game workload, evaluate thermal exposure, and allow an explicit policy before enabling it.

The report distinguishes:
- Supported: Android reports that the device implements the feature.
- Not supported: Android reports that the feature is not implemented.
- Not reported: the system service or capability query was unavailable.

Capability support does not mean the mode is active.

## Runtime profile refresh

The existing Automatic/Compatibility/Balanced/Performance/Battery Saver selection rules remain unchanged. When thermal status changes, the native profile is rebuilt from a fresh memory/power/thermal/topology snapshot. Existing safety overrides remain in effect: moderate thermal status lowers non-saver profiles to Compatibility, while severe thermal status or Battery Saver forces Battery Saver.

A manual Apply still works and immediately refreshes the report. Changing the saved preset is not required for event-driven safety downgrades.

## Tests

ThermalSessionTest.cpp validates interval accounting, moderate/severe threshold handling, unknown status behavior, timestamp rollback, duration formatting, and overflow safety. RuntimeProfileTest.cpp verifies sustained-mode support reporting without automatically enabling the mode.

## Remaining validation

- Run the full native CMake/CTest suite on a configured host.
- Build the Android APK with the documented SDK/NDK toolchain.
- Test listener registration/removal and power-save broadcasts on physical Android 10+ devices, including MediaTek Helio G88 through G100.
- Compare actual frame times and sustained game performance only after a real renderer and workload exist.
