#include <jni.h>

#include <cstdint>
#include <cstring>
#include <new>
#include <span>
#include <string>
#include <vector>

#include "Engine.h"
#include "GameLoader.h"
#include "HostCpuInfo.h"

namespace {

constexpr jsize kMaxSfoBytes = 1024 * 1024;
constexpr jsize kMaxEbootHeaderBytes = 64;

[[nodiscard]] jstring MakeJavaString(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

[[nodiscard]] bool CopyByteArray(
    JNIEnv* env,
    jbyteArray source,
    std::vector<std::uint8_t>& destination) {
    const jsize length = env->GetArrayLength(source);
    if (length < 0) {
        return false;
    }

    destination.resize(static_cast<std::size_t>(length));
    if (length == 0) {
        return true;
    }

    jbyte* bytes = env->GetByteArrayElements(source, nullptr);
    if (bytes == nullptr) {
        return false;
    }
    std::memcpy(destination.data(), bytes, static_cast<std::size_t>(length));
    env->ReleaseByteArrayElements(source, bytes, JNI_ABORT);
    return true;
}

}  // namespace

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

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeGetHostCpuInfo(
    JNIEnv* env,
    jclass /* clazz */) {
    try {
        const auto info = aot::hardware::DetectHostCpuInfo();
        return MakeJavaString(env, aot::hardware::FormatHostCpuInfoReport(info));
    } catch (...) {
        return env->NewStringUTF("Host CPU profile unavailable. Conservative execution settings must be used.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeInspectGameFiles(
    JNIEnv* env,
    jclass /* clazz */,
    jbyteArray param_sfo_array,
    jbyteArray eboot_header_array) {
    if (param_sfo_array == nullptr || eboot_header_array == nullptr) {
        return env->NewStringUTF("GAME INSPECTION FAILED\nRequired file data was not supplied.");
    }

    const jsize sfo_length = env->GetArrayLength(param_sfo_array);
    const jsize eboot_length = env->GetArrayLength(eboot_header_array);
    if (sfo_length <= 0 || sfo_length > kMaxSfoBytes ||
        eboot_length <= 0 || eboot_length > kMaxEbootHeaderBytes) {
        return env->NewStringUTF("GAME INSPECTION FAILED\nFile data size is outside the allowed inspection limits.");
    }

    try {
        std::vector<std::uint8_t> sfo_bytes;
        std::vector<std::uint8_t> eboot_header;
        if (!CopyByteArray(env, param_sfo_array, sfo_bytes) ||
            !CopyByteArray(env, eboot_header_array, eboot_header)) {
            return env->NewStringUTF("GAME INSPECTION FAILED\nCould not read selected file data.");
        }

        const auto result = aot::loader::InspectGameFiles(sfo_bytes, eboot_header);
        return MakeJavaString(env, aot::loader::FormatInspectionReport(result));
    } catch (const std::bad_alloc&) {
        return env->NewStringUTF("GAME INSPECTION FAILED\nNot enough memory to inspect these files.");
    } catch (...) {
        return env->NewStringUTF("GAME INSPECTION FAILED\nUnexpected native loader error.");
    }
}
