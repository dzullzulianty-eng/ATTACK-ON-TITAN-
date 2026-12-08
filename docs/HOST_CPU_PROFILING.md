# Host CPU profiling and topology — Stage 3A / 3D

## Purpose

This subsystem measures the Android host CPU that runs the emulator. It does not emulate the PS Vita guest CPU. The Vita guest CPU is separate and is being implemented as an ARMv7-A interpreter.

## Stage 3A: host ABI and instruction capabilities

- Native compile-time ABI macros identify whether the app process is ARM64, ARM32, x86_64, x86, or unknown.
- sysconf(_SC_NPROCESSORS_ONLN) reads the online logical CPU count.
- On Linux/Android ARM, getauxval(AT_HWCAP) supplies runtime instruction-capability flags.
- For AArch64, the report interprets ASIMD/NEON, AES, CRC32, and LSE atomics.
- For ARM32, it interprets the NEON HWCAP bit separately.
- If the operating system does not provide capability data, optional features remain disabled in the profile.

## Stage 3D: best-effort CPU topology

The native topology probe reads these Android/Linux sysfs attributes when the device kernel exposes them and the app process can read them:

- /sys/devices/system/cpu/online — the online logical CPU list.
- /sys/devices/system/cpu/cpuX/cpu_capacity — the kernel's per-CPU capacity value.
- /sys/devices/system/cpu/cpuX/topology/cluster_id — an optional kernel cluster identifier.

The online CPU list parser accepts bounded Linux cpulist syntax such as 0-3,6,8-9. It rejects malformed ranges, duplicates, and IDs outside the probe's bounded scan range. Per-core capacity is classified only when a valid capacity value is present for every online CPU. Partial or unreadable data is reported as unknown rather than extrapolated.

When capacity data is complete, the probe reports the number of capacity classes, the minimum-to-maximum capacity ratio, and the high/lower-capacity logical CPU group sizes. A CPU is placed in the top capacity group when its capacity is at least 95% of the highest reported capacity. This is a relative kernel-capacity grouping, not a measured benchmark result or an ARM core-model identification.

Cluster IDs are diagnostic only. Cluster IDs are counted only when each online CPU has a readable ID. Kernels are not required to expose every optional topology attribute, so "unavailable" is a supported and expected fallback on some devices.

## Helio G88 through G100 target range

The app is built for Android arm64-v8a. The runtime probe can run across compatible Helio G88–G100 devices without hard-coded chipset names. Stage 3D can distinguish relative CPU capacity groups only when the kernel supplies complete per-CPU capacity data. It does not infer Cortex-A75/A76/A55 identity from logical CPU numbering, maximum frequency, or marketing names.

Device firmware, kernel configuration, CPU hotplug state, sysfs permissions, and Android vendor changes can affect which attributes are visible. The app must continue to work when those files are missing.

## Advisory worker ceiling

When a complete heterogeneous capacity map is available, the performance preview caps its proposed CPU-intensive worker ceiling to the number of logical CPUs in the top capacity group. On a homogeneous host, the complete top group contains all online CPUs. When topology data is missing or partial, the profile keeps its previous preset-based fallback.

This is only a recommendation. The app does not create guest worker threads, change CPU affinity, pin threads to big/little cores, or override Android's scheduler.

## Separate GPU path

Stage 3D does not identify Mali GPU models, query Vulkan devices, create an OpenGL ES context, or translate the Vita SGX543MP4+ command stream. GPU capability probing and rendering are separate tasks.

## Real-device validation still required

Host-side synthetic tests validate parsing, grouping, partial-data behavior, and fallback logic. They do not verify sysfs permissions or actual topology on a physical phone. Validate on real G88, G95/G96, and G99/G100 devices before tuning thresholds or adding affinity-based scheduling.
