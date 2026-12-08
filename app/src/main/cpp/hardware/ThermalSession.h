#pragma once

#include <cstdint>
#include <mutex>
#include <string>

namespace aot::hardware {

struct ThermalSessionSnapshot final {
    std::int32_t current_thermal_status{-1};
    std::uint64_t monitored_duration_ms{0U};
    std::uint64_t moderate_or_worse_duration_ms{0U};
    std::uint64_t severe_or_worse_duration_ms{0U};
    bool initialized{false};
};

/**
 * Accumulates Android thermal-status exposure for one foreground monitoring session.
 * It does not measure temperature, CPU frequency, frame time, or benchmark throughput.
 */
class ThermalSessionTracker final {
public:
    void Reset(std::int32_t thermal_status, std::uint64_t elapsed_realtime_ms);
    void Update(std::int32_t thermal_status, std::uint64_t elapsed_realtime_ms);
    [[nodiscard]] ThermalSessionSnapshot Snapshot(std::uint64_t elapsed_realtime_ms) const;

private:
    static std::int32_t NormalizeStatus(std::int32_t status) noexcept;
    void AccumulateUntil(std::uint64_t elapsed_realtime_ms) noexcept;

    mutable std::mutex mutex_;
    ThermalSessionSnapshot state_{};
    std::uint64_t last_observation_ms_{0U};
};

[[nodiscard]] std::string FormatThermalSessionReport(const ThermalSessionSnapshot& snapshot);

}  // namespace aot::hardware
