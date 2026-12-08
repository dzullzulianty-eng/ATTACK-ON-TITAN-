# Device performance profiles — Stage 3C / 3D / 3E

## Goal

Provide consistent, user-selectable compatibility presets for Android ARM64 devices in the MediaTek Helio G88 through G100 target range. The profile adapts to resources and conditions reported by Android instead of matching a marketing chipset string.

## Android system inputs

- Native host ABI and online logical CPU count from Stage 3A.
- Best-effort per-core CPU capacity and optional cluster IDs from Stage 3D Android/Linux sysfs probing.
- Total system RAM and available RAM from ActivityManager.MemoryInfo.
- Android lowMemory and low-RAM device flags.
- Battery/power-save state from PowerManager.isPowerSaveMode().
- Thermal status from PowerManager.getCurrentThermalStatus() on Android API 29+.
- Event-driven thermal-status changes on Android API 29+ and Battery Saver change broadcasts.
- Sustained Performance Mode capability from PowerManager.isSustainedPerformanceModeSupported() on API 24+.

availMem is a system-level estimate of available memory. It is not the same as completely unused/free RAM.

## Presets

| Preset | Render scale | Texture-cache budget | Advisory background-job limit | CPU-intensive worker ceiling before topology cap | Frame target |
|---|---:|---:|---:|---:|---:|
| Compatibility | 50% | 64 MiB | 1 | 1 | 30 FPS |
| Balanced | 75% | 128 MiB | 2 | 2 | 30 FPS |
| Performance | 100% | 192 MiB | 3 | 3 | 30 FPS |
| Battery Saver | 50% | 64 MiB | 1 | 1 | 20 FPS |

These are proposed values only. No renderer, frame pacer, cache, or worker pool currently applies them.

## Thermal and power behavior

- On API 29+, Android thermal-status events rebuild the profile from current system memory, power, thermal, and topology information.
- On all supported Android versions, Battery Saver change broadcasts rebuild the profile.
- Returning to the foreground refreshes the current snapshot.
- The native selection rules remain unchanged: Severe thermal status or worse, or Battery Saver, forces Battery Saver; Moderate status lowers non-saver profiles to Compatibility.
- On API 26–28, thermal event monitoring is unavailable and thermal status remains unknown. Memory, power-save, topology, and foreground refreshes continue to work.
- Listener and receiver registrations exist only while MainActivity is started. No background service or polling loop is used.

## Sustained Performance Mode

The app reports whether Android says Sustained Performance Mode is supported. It does not enable the mode or assume support guarantees a performance gain. The feature is not requested until a real renderer/workload exists and actual frame-time/thermal behavior can be measured.

## Thermal-session exposure metric

While MainActivity is foregrounded, the native tracker accumulates:
- Total foreground monitoring duration.
- Duration while Android reports MODERATE or worse.
- Duration while Android reports SEVERE or worse.

The foreground monitoring session resets each time MainActivity starts. The tracker uses elapsed realtime timestamps and ignores unknown/out-of-range thermal states when counting thermal exposure.

This is not a physical temperature sensor reading and is not CPU/GPU frequency, utilization, frame pacing, FPS, or benchmark performance. Vendor thermal policy may vary by device and firmware.

## Topology interpretation

The kernel's cpu_capacity attribute is a relative capacity signal. The app reports capacity classes and ratios; it does not identify Cortex-A75/A76/A55 cores, infer the Helio SKU, or assume CPU indexes map to big/little classes. Optional topology cluster_id values are shown only when available on every online CPU.

## Important current limitations

- The current A32 interpreter is not connected to a complete guest CPU scheduler.
- Render scale, texture-cache budget, background-job concurrency, CPU-intensive worker ceiling, and frame target remain advisory only.
- The selected preset is saved in SharedPreferences. The profile is recalculated on user Apply, foreground start, thermal change, and Battery Saver change.
- The project does not measure CPU temperature in degrees, sustained clock frequency, GPU frequency, frame time, FPS, or benchmark throughput.
- No worker threads are created, and no CPU affinity is changed.

## Helio compatibility strategy

The detector does not pretend to know the exact G88, G95, G96, G99, or G100 SKU from core count. Memory configurations, vendor kernel exposure, current background load, and thermal state can differ even within a chipset family.

To validate for release, run the same real game workload on physical G88, G95/G96, and G99/G100 devices at multiple RAM variants and thermal states. Record actual frame times and memory pressure after a real runtime and renderer exist, then adjust thresholds from measurements—not guesses.
