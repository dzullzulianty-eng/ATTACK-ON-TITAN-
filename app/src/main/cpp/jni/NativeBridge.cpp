#include <jni.h>

#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "Engine.h"
#include "GameLoader.h"
#include "HostCpuInfo.h"
#include "HostCpuTopology.h"
#include "RuntimeProfile.h"
#include "ThermalSession.h"

namespace {

constexpr jsize kMaxSfoBytes = 1024 * 1024;
constexpr jsize kMaxEbootHeaderBytes = 64;

[[nodiscard]] jstring MakeJavaString(JNIEnv* env, const std::string& value) {
    return env->NewStringUTF(value.c_str());
}

[[nodiscard]] std::uint64_t SanitizeElapsedRealtime(const jlong value) noexcept {
    return value >= 0 ? static_cast<std::uint64_t>(value) : 0U;
}

[[nodiscard]] aot::hardware::ThermalSessionTracker& GetThermalSessionTracker() {
    static aot::hardware::ThermalSessionTracker tracker;
    return tracker;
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
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeGetHostCpuTopology(
    JNIEnv* env,
    jclass /* clazz */) {
    try {
        const auto topology = aot::hardware::DetectHostCpuTopology();
        return MakeJavaString(env, aot::hardware::FormatHostCpuTopologyReport(topology));
    } catch (...) {
        return env->NewStringUTF("CPU topology probe failed. Core classes remain unknown and no affinity changes are applied.");
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeBuildPerformanceProfile(
    JNIEnv* env,
    jclass /* clazz */,
    jint requested_preset,
    jlong total_memory_bytes,
    jlong available_memory_bytes,
    jboolean low_ram_device,
    jboolean low_memory,
    jboolean power_save_mode,
    jint thermal_status,
    jint sustained_performance_mode_support) {
    try {
        aot::hardware::RuntimeEnvironment environment{};
        environment.cpu = aot::hardware::DetectHostCpuInfo();
        environment.topology = aot::hardware::DetectHostCpuTopology();
        environment.total_memory_bytes = total_memory_bytes > 0
            ? static_cast<std::uint64_t>(total_memory_bytes) : 0U;
        environment.available_memory_bytes = available_memory_bytes > 0
            ? static_cast<std::uint64_t>(available_memory_bytes) : 0U;
        environment.low_ram_device = low_ram_device == JNI_TRUE;
        environment.low_memory = low_memory == JNI_TRUE;
        environment.power_save_mode = power_save_mode == JNI_TRUE;
        environment.thermal_status = (thermal_status >= -1 && thermal_status <= 6)
            ? static_cast<std::int32_t>(thermal_status) : -1;
        environment.sustained_performance_mode_info_available =
            sustained_performance_mode_support == 0 || sustained_performance_mode_support == 1;
        environment.sustained_performance_mode_supported =
            sustained_performance_mode_support == 1;

        const auto requested = aot::hardware::ParsePerformancePreset(requested_preset);
        const auto profile = aot::hardware::BuildRuntimePerformanceProfile(environment, requested);
        return MakeJavaString(env, aot::hardware::FormatRuntimePerformanceProfile(environment, profile));
    } catch (const std::bad_alloc&) {
        return env->NewStringUTF("Performance profile unavailable: insufficient memory. Use Compatibility settings.");
    } catch (...) {
        return env->NewStringUTF("Performance profile unavailable. Conservative settings must be used.");
    }
}

extern "C" JNIEXPORT void JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeResetThermalSession(
    JNIEnv* /* env */,
    jclass /* clazz */,
    jint thermal_status,
    jlong elapsed_realtime_ms) {
    try {
        GetThermalSessionTracker().Reset(
            thermal_status,
            SanitizeElapsedRealtime(elapsed_realtime_ms));
    } catch (...) {
        // Keep exceptions inside the JNI boundary.
    }
}

extern "C" JNIEXPORT jstring JNICALL
Java_com_dzullzulianty_aotfreedom_NativeBridge_nativeUpdateThermalSession(
    JNIEnv* env,
    jclass /* clazz */,
    jint thermal_status,
    jlong elapsed_realtime_ms) {
    try {
        auto& tracker = GetThermalSessionTracker();
        const auto elapsed = SanitizeElapsedRealtime(elapsed_realtime_ms);
        tracker.Update(thermal_status, elapsed);
        return MakeJavaString(
            env,
            aot::hardware::FormatThermalSessionReport(tracker.Snapshot(elapsed)));
    } catch (...) {
        return env->NewStringUTF(
            "Thermal session monitor unavailable. The device thermal status remains available separately.");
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
