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
}
