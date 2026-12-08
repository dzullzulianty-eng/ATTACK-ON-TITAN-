# Device performance profiles — Stage 3C / 3D

## Goal

Provide consistent, user-selectable compatibility presets for Android ARM64 devices in the MediaTek Helio G88 through G100 target range. The profile adapts to resources and conditions reported by the running Android system instead of matching a marketing chipset string.

## Android system inputs

- Native host ABI and online logical CPU count from Stage 3A.
- Best-effort per-core CPU capacity and optional cluster IDs from Stage 3D Android/Linux sysfs probing.
- Total system RAM and available RAM from ActivityManager.MemoryInfo.
- Android lowMemory signal from ActivityManager.MemoryInfo.
- Android low-RAM device classification from ActivityManager.isLowRamDevice().
- Battery/power-save state from PowerManager.isPowerSaveMode().
- Current thermal status from PowerManager.getCurrentThermalStatus() on Android API 29 and later. Older versions report the thermal state as unavailable.

availMem is a system-level estimate of available memory. It is not the same as completely unused/free RAM.

## Presets

The preview uses the following proposed settings:

| Preset | Render scale | Texture-cache budget | Advisory background-job limit | CPU-intensive worker ceiling before topology cap | Frame target |
|---|---:|---:|---:|---:|---:|
| Compatibility | 50% | 64 MiB | 1 | 1 | 30 FPS |
| Balanced | 75% | 128 MiB | 2 | 2 | 30 FPS |
| Performance | 100% | 192 MiB | 3 | 3 | 30 FPS |
| Battery Saver | 50% | 64 MiB | 1 | 1 | 20 FPS |

Automatic is not a separate render-quality tier; it chooses Compatibility, Balanced, or Battery Saver according to the current system snapshot.

## Selection and safety rules

- Severe thermal status or worse, or Android power-save mode, forces Battery Saver.
- Android low-memory, low-RAM, unavailable/zero RAM data, total RAM below 4 GiB, or available RAM below 768 MiB forces Compatibility unless Battery Saver already applies.
- Moderate thermal status reduces non-battery profiles to Compatibility.
- Balanced requires ARM64, at least six online logical CPUs, at least 4 GiB total RAM, and at least 1 GiB available RAM.
- Performance requires ARM64, at least eight online logical CPUs, at least 6 GiB total RAM, and at least 1536 MiB available RAM.
- If Performance requirements are not met but Balanced requirements are met, Performance is reduced to Balanced.
- If host information is unknown or not ARM64, aggressive profiles are not enabled.
- CPU topology is an advisory adjustment only. When all online per-core capacity values are present and show heterogeneous capacity, CPU-intensive worker concurrency is capped to the number of CPUs at least 95% of the highest reported capacity.
- Missing or partial topology information does not disable an otherwise qualified profile; it preserves the preset's existing worker-concurrency fallback.

These are conservative policy thresholds for a preview implementation. They are not benchmark-derived chipset rankings.

## Topology interpretation

The kernel's cpu_capacity attribute is used as a relative capacity signal. The app reports capacity classes and ratios; it does not identify Cortex-A75/A76/A55 cores, infer the Helio SKU, or assume CPU indexes map to big/little classes. The optional topology/cluster_id value is displayed only when available on every online CPU.

## Important current limitations

The current A32 interpreter is not connected to a complete guest CPU scheduler. The project has no game renderer, render-scale implementation, texture cache, frame pacer, or parallel background worker pool. Therefore:

- Render scale is a proposed percentage only.
- Texture-cache budget is a future allocation limit only.
- Background-job concurrency is an advisory ceiling only, not the number of running guest CPU cores.
- CPU-intensive worker ceiling is an advisory limit and does not create workers or pin them to selected CPUs.
- Frame rate is a future target/cap proposal; it does not mean the game currently runs at that rate.
- The selected preset is saved in SharedPreferences, but it does not change graphics quality or CPU execution yet.
- The profile is recalculated when the user presses Apply; a thermal listener and continuous adaptation have not been implemented.

## Helio compatibility strategy

The detector does not pretend to know the exact G88, G95, G96, G99, or G100 SKU from core count. Memory configurations, vendor kernel exposure, current background load, and thermal state can differ even within a chipset family. This Stage 3C/3D policy adapts to the reported system snapshot and leaves real-device calibration as an explicit task.

To validate this for release, run the same workload on physical G88, G95/G96, and G99/G100 devices at multiple RAM variants and thermal states, record frame pacing and memory pressure, then adjust thresholds from measured data—not guesses.
