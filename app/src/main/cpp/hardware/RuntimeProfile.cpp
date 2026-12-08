#include "RuntimeProfile.h"

#include <algorithm>
#include <sstream>
#include <utility>

namespace aot::hardware {
namespace {

constexpr std::uint64_t kMiB = 1024ULL * 1024ULL;
constexpr std::uint64_t kGiB = 1024ULL * kMiB;
constexpr std::uint64_t kCompatibilityMinimumRam = 4ULL * kGiB;
constexpr std::uint64_t kCriticalAvailableRam = 768ULL * kMiB;
constexpr std::uint64_t kBalancedAvailableRam = 1024ULL * kMiB;
constexpr std::uint64_t kPerformanceMinimumRam = 6ULL * kGiB;
constexpr std::uint64_t kPerformanceAvailableRam = 1536ULL * kMiB;
constexpr std::uint32_t kMinimumBalancedCores = 6U;
constexpr std::uint32_t kMinimumPerformanceCores = 8U;

[[nodiscard]] bool IsArm64Host(const RuntimeEnvironment& environment) noexcept {
    return environment.cpu.architecture == HostArchitecture::Arm64;
}

[[nodiscard]] bool IsSevereThermalState(const std::int32_t status) noexcept {
    return status >= 3;
}

[[nodiscard]] bool IsModerateThermalState(const std::int32_t status) noexcept {
    return status == 2;
}

[[nodiscard]] bool HasCriticalMemoryPressure(const RuntimeEnvironment& environment) noexcept {
    if (environment.low_ram_device || environment.low_memory) return true;
    if (environment.total_memory_bytes == 0U || environment.available_memory_bytes == 0U) return true;
    if (environment.total_memory_bytes < kCompatibilityMinimumRam) return true;
    return environment.available_memory_bytes < kCriticalAvailableRam;
}

[[nodiscard]] bool MeetsBalancedRequirements(const RuntimeEnvironment& environment) noexcept {
    if (!IsArm64Host(environment)) return false;
    if (environment.cpu.online_logical_cpu_count < kMinimumBalancedCores) return false;
    if (environment.total_memory_bytes < kCompatibilityMinimumRam) return false;
    if (environment.available_memory_bytes < kBalancedAvailableRam) return false;
    return true;
}

[[nodiscard]] bool MeetsPerformanceRequirements(const RuntimeEnvironment& environment) noexcept {
    if (!MeetsBalancedRequirements(environment)) return false;
    if (environment.cpu.online_logical_cpu_count < kMinimumPerformanceCores) return false;
    if (environment.total_memory_bytes < kPerformanceMinimumRam) return false;
    if (environment.available_memory_bytes < kPerformanceAvailableRam) return false;
    return true;
}

[[nodiscard]] RuntimePerformanceProfile MakeBaseProfile(
    const PerformancePreset requested,
    const PerformancePreset effective) noexcept {
    RuntimePerformanceProfile profile{};
    profile.requested = requested;
    profile.effective = effective;

    switch (effective) {
        case PerformancePreset::Compatibility:
            profile.render_scale_percent = 50U;
            profile.texture_cache_budget_mib = 64U;
            profile.advisory_background_worker_limit = 1U;
            profile.advisory_cpu_intensive_worker_limit = 1U;
            profile.target_frame_rate = 30U;
            profile.dynamic_resolution = false;
            break;

        case PerformancePreset::Balanced:
            profile.render_scale_percent = 75U;
            profile.texture_cache_budget_mib = 128U;
            profile.advisory_background_worker_limit = 2U;
            profile.advisory_cpu_intensive_worker_limit = 2U;
            profile.target_frame_rate = 30U;
            profile.dynamic_resolution = true;
            break;

        case PerformancePreset::Performance:
            profile.render_scale_percent = 100U;
            profile.texture_cache_budget_mib = 192U;
            profile.advisory_background_worker_limit = 3U;
            profile.advisory_cpu_intensive_worker_limit = 3U;
            profile.target_frame_rate = 30U;
            profile.dynamic_resolution = true;
            break;

        case PerformancePreset::BatterySaver:
            profile.render_scale_percent = 50U;
            profile.texture_cache_budget_mib = 64U;
            profile.advisory_background_worker_limit = 1U;
            profile.advisory_cpu_intensive_worker_limit = 1U;
            profile.target_frame_rate = 20U;
            profile.dynamic_resolution = false;
            break;

        case PerformancePreset::Automatic:
        default:
            profile.effective = PerformancePreset::Compatibility;
            profile.render_scale_percent = 50U;
            profile.texture_cache_budget_mib = 64U;
            profile.advisory_background_worker_limit = 1U;
            profile.advisory_cpu_intensive_worker_limit = 1U;
            profile.target_frame_rate = 30U;
            profile.dynamic_resolution = false;
            break;
    }
    return profile;
}

[[nodiscard]] const char* GetThermalStatusName(const std::int32_t status) noexcept {
    switch (status) {
        case 0: return "None";
        case 1: return "Light";
        case 2: return "Moderate";
        case 3: return "Severe";
        case 4: return "Critical";
        case 5: return "Emergency";
        case 6: return "Shutdown";
        default: return "Unavailable";
    }
}

[[nodiscard]] std::uint64_t NormalizeAvailableMemory(const RuntimeEnvironment& environment) noexcept {
    if (environment.total_memory_bytes == 0U) return environment.available_memory_bytes;
    return std::min(environment.available_memory_bytes, environment.total_memory_bytes);
}

[[nodiscard]] std::uint64_t ToMiB(const std::uint64_t bytes) noexcept {
    return bytes / kMiB;
}

}  // namespace

PerformancePreset ParsePerformancePreset(const std::int32_t value) noexcept {
    if (value < static_cast<std::int32_t>(PerformancePreset::Automatic) ||
        value > static_cast<std::int32_t>(PerformancePreset::BatterySaver)) {
        return PerformancePreset::Automatic;
    }
    return static_cast<PerformancePreset>(value);
}

const char* GetPerformancePresetName(const PerformancePreset preset) noexcept {
    switch (preset) {
        case PerformancePreset::Automatic: return "Automatic";
        case PerformancePreset::Compatibility: return "Compatibility";
        case PerformancePreset::Balanced: return "Balanced";
        case PerformancePreset::Performance: return "Performance";
        case PerformancePreset::BatterySaver: return "Battery Saver";
        default: return "Compatibility";
    }
}

RuntimePerformanceProfile BuildRuntimePerformanceProfile(
    const RuntimeEnvironment& environment,
    const PerformancePreset requested) {
    const bool severe_thermal = IsSevereThermalState(environment.thermal_status);
    const bool moderate_thermal = IsModerateThermalState(environment.thermal_status);
    const bool critical_memory = HasCriticalMemoryPressure(environment);
    const bool balanced_ready = MeetsBalancedRequirements(environment);
    const bool performance_ready = MeetsPerformanceRequirements(environment);

    PerformancePreset effective = requested;
    bool thermal_override = false;
    bool memory_override = false;
    std::string reason;

    if (requested == PerformancePreset::Automatic) {
        if (environment.power_save_mode || severe_thermal) {
            effective = PerformancePreset::BatterySaver;
            thermal_override = severe_thermal;
            reason = environment.power_save_mode
                ? "Android power-saving mode is active."
                : "Android reports severe thermal throttling or worse.";
        } else if (critical_memory || moderate_thermal || !balanced_ready) {
            effective = PerformancePreset::Compatibility;
            memory_override = critical_memory;
            reason = critical_memory
                ? "Available memory is low or device memory information is incomplete."
                : (moderate_thermal
                    ? "Android reports moderate thermal throttling."
                    : "Host capability data is below the balanced profile requirements.");
        } else {
            effective = PerformancePreset::Balanced;
            reason = "Balanced profile selected from current ARM64, CPU-count, and memory data.";
        }
    } else if (environment.power_save_mode || severe_thermal) {
        if (requested != PerformancePreset::BatterySaver) {
            effective = PerformancePreset::BatterySaver;
            thermal_override = severe_thermal;
            reason = environment.power_save_mode
                ? "Safety override: Android power-saving mode is active."
                : "Safety override: severe thermal throttling or worse.";
        } else {
            reason = "Battery saver was selected by the user.";
        }
    } else if (requested == PerformancePreset::BatterySaver) {
        reason = "Battery saver was selected by the user.";
    } else if (requested == PerformancePreset::Compatibility) {
        reason = "Compatibility profile was selected by the user.";
    } else if (critical_memory || moderate_thermal) {
        effective = PerformancePreset::Compatibility;
        memory_override = critical_memory;
        reason = critical_memory
            ? "Safety override: low-memory state requires the compatibility profile."
            : "Safety override: moderate thermal throttling requires the compatibility profile.";
    } else if (requested == PerformancePreset::Performance && !performance_ready) {
        effective = balanced_ready ? PerformancePreset::Balanced : PerformancePreset::Compatibility;
        reason = balanced_ready
            ? "Performance profile is unavailable on this host snapshot; reduced to Balanced."
            : "Performance requirements are not met; reduced to Compatibility.";
    } else if (requested == PerformancePreset::Balanced && !balanced_ready) {
        effective = PerformancePreset::Compatibility;
        reason = "Balanced requirements are not met; reduced to Compatibility.";
    } else {
        reason = requested == PerformancePreset::Performance
            ? "Performance requirements are met by the current host snapshot."
            : "Balanced requirements are met by the current host snapshot.";
    }

    RuntimePerformanceProfile profile = MakeBaseProfile(requested, effective);
    if (environment.topology.capacity_data_complete &&
        environment.topology.high_capacity_logical_cpu_count > 0U) {
        profile.advisory_cpu_intensive_worker_limit = std::min(
            profile.advisory_cpu_intensive_worker_limit,
            environment.topology.high_capacity_logical_cpu_count);
    }
    profile.thermal_safety_override = thermal_override;
    profile.memory_safety_override = memory_override;
    profile.reason = std::move(reason);
    return profile;
}

std::string FormatRuntimePerformanceProfile(
    const RuntimeEnvironment& environment,
    const RuntimePerformanceProfile& profile) {
    std::ostringstream report;
    report << "Requested: " << GetPerformancePresetName(profile.requested)
           << "\nEffective: " << GetPerformancePresetName(profile.effective)
           << "\nHost architecture: " << GetHostArchitectureName(environment.cpu.architecture)
           << "\nOnline logical CPUs: " << environment.cpu.online_logical_cpu_count
           << "\nCPU capacity data: " << (environment.topology.capacity_data_complete ? "complete" : "unavailable or partial")
           << "\nHigh-capacity logical CPUs: " << environment.topology.high_capacity_logical_cpu_count
           << "\nLower-capacity logical CPUs: " << environment.topology.lower_capacity_logical_cpu_count
           << "\nKernel CPU clusters: " << (environment.topology.cluster_data_complete
                ? std::to_string(environment.topology.cluster_count) : "not fully exposed")
           << "\nSystem RAM: " << ToMiB(environment.total_memory_bytes) << " MiB"
           << "\nAvailable RAM: " << ToMiB(NormalizeAvailableMemory(environment)) << " MiB"
           << "\nLow-RAM device: " << (environment.low_ram_device ? "yes" : "no")
           << "\nSystem low-memory warning: " << (environment.low_memory ? "yes" : "no")
           << "\nPower saver: " << (environment.power_save_mode ? "on" : "off")
           << "\nThermal status: " << GetThermalStatusName(environment.thermal_status)
           << "\nSustained Performance Mode support: "
           << (!environment.sustained_performance_mode_info_available
                ? "not reported"
                : (environment.sustained_performance_mode_supported ? "supported" : "not supported"))
           << "\nSustained Performance Mode request: not enabled by this preview"
           << "\nPlanned render scale: " << profile.render_scale_percent << "%"
           << "\nPlanned texture-cache budget: " << profile.texture_cache_budget_mib << " MiB"
           << "\nAdvisory background concurrency: " << profile.advisory_background_worker_limit
           << "\nAdvisory CPU-intensive worker ceiling: " << profile.advisory_cpu_intensive_worker_limit
           << "\nPlanned frame target: " << profile.target_frame_rate << " FPS"
           << "\nDynamic resolution: " << (profile.dynamic_resolution ? "enabled" : "disabled")
           << "\nReason: " << profile.reason
           << "\nStatus: configuration preview only; renderer, frame pacer, cache, and worker pool are not connected.";
    return report.str();
}

}  // namespace aot::hardware
