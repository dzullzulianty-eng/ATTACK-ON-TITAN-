# Host CPU profiling — Stage 3A

## Purpose

This subsystem measures the Android CPU that runs the emulator. It does not emulate the PS Vita CPU. The Vita guest CPU is separate and is being implemented as an ARMv7-A interpreter.

## Detection method

- Native compile-time ABI macros identify whether the app process is ARM64, ARM32, x86_64, x86, or unknown.
- sysconf(_SC_NPROCESSORS_ONLN) reads the online logical CPU count.
- On Linux/Android ARM, getauxval(AT_HWCAP) supplies runtime instruction-capability flags.
- For AArch64, the report interprets ASIMD/NEON, AES, CRC32, and LSE atomics.
- For ARM32, it interprets the NEON HWCAP bit separately.
- If the operating system does not provide capability data, optional features remain disabled in the profile. Unknown capability must not silently enable an optimized code path.

## Helio G88 through G100 target range

The app is built for Android arm64-v8a. The same runtime probe can run across compatible Helio G88–G100 devices. Stage 3A does not hard-code chipset names or infer a Cortex-A75/A76/A55 cluster layout from logical CPU count.

Device marketing names, CPU clusters, firmware, and exposed ISA flags are different kinds of information. Later performance work must benchmark real devices and must not assume that a logical CPU index is always a big or little core.

## Worker limits

Stage 3A reports an advisory logical CPU count. It does not start threads or pin threads to physical core IDs.

## Separate GPU path

Helio is a system-on-chip family; Mali is the GPU family in many target devices. Stage 3A does not identify Mali models, query Vulkan devices, create an OpenGL ES context, or translate the Vita SGX543MP4+ command stream. GPU capability probing and rendering are separate tasks.

## Follow-up

Stage 3C combines this host CPU snapshot with Android memory, low-memory, power-save, and thermal signals to select a conservative device profile. The exact profile and its limitations are documented in DEVICE_PERFORMANCE_PROFILES.md.
