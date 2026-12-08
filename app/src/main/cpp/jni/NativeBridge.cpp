#include <jni.h>

#include "Engine.h"

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeGetEngineInfo(
    JNIEnv* env,
    jclass /* clazz */) {
    const auto info = aot::engine::GetEngineInfo();
    return env->NewStringUTF(info.data());
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeGetEngineStatus(
    JNIEnv* env,
    jclass /* clazz */) {
    const auto status = aot::engine::GetEngineStatus();
    return env->NewStringUTF(status.data());
}
