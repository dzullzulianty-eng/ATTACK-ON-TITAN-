#pragma once

#include "HostCpuInfo.h"
#include "HostCpuTopology.h"

#include <cstdint>
#include <string>

namespace aot::hardware {

enum class PerformancePreset : std::uint8_t {
    Automatic = 0,
    Compatibility = 1,
    Balanced = 2,
    Performance = 3,
    BatterySaver = 4,
};

struct RuntimeEnvironment final {
    HostCpuInfo cpu{};
    HostCpuTopology topology{};
    std::uint64_t total_memory_bytes{0U};
    std::uint64_t available_memory_bytes{0U};
    bool low_ram_device{false};
    bool low_memory{false};
    bool power_save_mode{false};
    // Android PowerManager thermal status: NONE=0, LIGHT=1, MODERATE=2,
    // SEVERE=3, CRITICAL=4, EMERGENCY=5, SHUTDOWN=6; -1 means unavailable.
    std::int32_t thermal_status{-1};
    bool sustained_performance_mode_info_available{false};
    bool sustained_performance_mode_supported{false};
};

/**
 * Tuning proposal for a future Vita runtime/renderer.
 * The current A32 interpreter has no renderer, frame pacer, texture cache,
 * or worker pool, so these values are reported as recommendations only.
 */
struct RuntimePerformanceProfile final {
    PerformancePreset requested{PerformancePreset::Automatic};
    PerformancePreset effective{PerformancePreset::Compatibility};
    std::uint32_t render_scale_percent{50U};
    std::uint32_t texture_cache_budget_mib{64U};
    std::uint32_t advisory_background_worker_limit{1U};
    std::uint32_t advisory_cpu_intensive_worker_limit{1U};
    std::uint32_t target_frame_rate{30U};
    bool dynamic_resolution{false};
    bool thermal_safety_override{false};
    bool memory_safety_override{false};
    std::string reason;
};

[[nodiscard]] PerformancePreset ParsePerformancePreset(std::int32_t value) noexcept;
[[nodiscard]] const char* GetPerformancePresetName(PerformancePreset preset) noexcept;
[[nodiscard]] RuntimePerformanceProfile BuildRuntimePerformanceProfile(
    const RuntimeEnvironment& environment,
    PerformancePreset requested);
[[nodiscard]] std::string FormatRuntimePerformanceProfile(
    const RuntimeEnvironment& environment,
    const RuntimePerformanceProfile& profile);

}  // namespace aot::hardware
