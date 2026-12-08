# Host CPU profiling — Stage 3A

## Purpose

This subsystem measures the capabilities of the Android CPU that runs the emulator. It does not emulate the PS Vita CPU. The Vita guest CPU will be implemented separately as an ARMv7-A interpreter before any ARM64 dynamic recompiler is considered.

## Detection method

- Native compile-time ABI macros identify whether the app process is ARM64, ARM32, x86_64, x86, or unknown.
- sysconf(_SC_NPROCESSORS_ONLN) reads the online logical CPU count.
- On Linux/Android ARM, getauxval(AT_HWCAP) supplies runtime instruction-capability flags.
- For AArch64, the report interprets ASIMD/NEON, AES, CRC32, and LSE atomics.
- For ARM32, it interprets the NEON HWCAP bit separately.
- If the operating system does not provide capability data, optional features remain disabled in the profile. This is intentional: unknown capability must not silently enable an optimized code path.

## Helio G88 through G100 target range

The app is built for Android arm64-v8a. The same conservative runtime probe can run across the requested Helio G88–G100 family and other compatible ARM64 Android devices. The Stage 3A detector does not hard-code chipset names or infer a Cortex-A75/A76/A55 core layout from the number of logical CPUs.

This is deliberate. Device marketing names, CPU clusters, firmware, and exposed ISA flags are different kinds of information. Later performance work must benchmark actual hardware and use verified runtime capabilities before enabling specialized paths. It must not assume that a logical CPU index is always a “big” or “little” core.

## Worker limit and scheduling

The reported worker limit is an advisory upper bound: min(online logical CPUs, 4 Vita guest CPU cores).

It does not start threads, guarantee four fast cores, or promise 30 FPS. Android retains control of thread scheduling. The emulator will not pin worker threads to assumed CPU core IDs.

## Separate GPU path

Helio is a system-on-chip family; Mali is the GPU family found in many of the target devices. This Stage 3A module is CPU-only. It does not identify Mali models, query Vulkan devices, create an OpenGL ES context, or translate the Vita SGX543MP4+ command stream. GPU capability probing and rendering are separate tasks in the graphics stage.

## Not yet implemented

- Per-core topology and big.LITTLE cluster discovery.
- Frequency, thermal, and sustained-performance profiling.
- Exact SoC/model identification.
- ARM64 JIT or native optimized execution kernels.
- PS Vita ARMv7-A instruction interpretation.
