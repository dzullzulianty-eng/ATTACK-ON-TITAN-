package com.dzullzulianty.aotfreedom;

/** Small, stable JNI boundary between the Android UI and the native engine. */
public final class NativeBridge {
    static {
        System.loadLibrary("aot_engine");
    }

    private NativeBridge() {
        // Utility class.
    }

    public static native String nativeGetEngineInfo();

    public static native String nativeGetEngineStatus();

    /** Returns runtime host CPU ABI, HWCAP features, and a conservative worker limit. */
    public static native String nativeGetHostCpuInfo();

    /** Returns best-effort per-core capacity and kernel cluster topology diagnostics. */
    public static native String nativeGetHostCpuTopology();

    /**
     * Builds an adaptive tuning preview from Android memory, power, thermal, and host-topology signals.
     * The returned values are recommendations; runtime rendering/worker systems are not connected yet.
     */
    public static native String nativeBuildPerformanceProfile(
            int requestedPreset,
            long totalMemoryBytes,
            long availableMemoryBytes,
            boolean lowRamDevice,
            boolean lowMemory,
            boolean powerSaveMode,
            int thermalStatus,
            int sustainedPerformanceModeSupport
    );

    /** Starts a new foreground thermal-exposure monitoring session. */
    public static native void nativeResetThermalSession(int thermalStatus, long elapsedRealtimeMs);

    /** Records a thermal-status transition and returns current session exposure totals. */
    public static native String nativeUpdateThermalSession(int thermalStatus, long elapsedRealtimeMs);

    /**
     * Inspects a bounded PARAM.SFO byte array and the first bytes of eboot.bin.
     * This validates metadata and header prefixes only; it does not authenticate or execute the game.
     */
    public static native String nativeInspectGameFiles(byte[] paramSfo, byte[] ebootHeader);
}
