#include "ThermalSession.h"

#include <iomanip>
#include <limits>
#include <sstream>

namespace aot::hardware {
namespace {

[[nodiscard]] std::uint64_t SaturatingAdd(
    const std::uint64_t lhs,
    const std::uint64_t rhs) noexcept {
    if (rhs > std::numeric_limits<std::uint64_t>::max() - lhs) {
        return std::numeric_limits<std::uint64_t>::max();
    }
    return lhs + rhs;
}

[[nodiscard]] std::string FormatDuration(const std::uint64_t milliseconds) {
    const std::uint64_t total_seconds = milliseconds / 1000U;
    const std::uint64_t hours = total_seconds / 3600U;
    const std::uint64_t minutes = (total_seconds / 60U) % 60U;
    const std::uint64_t seconds = total_seconds % 60U;
    std::ostringstream output;
    output << std::setfill('0') << std::setw(2) << hours << ':'
           << std::setw(2) << minutes << ':' << std::setw(2) << seconds;
    return output.str();
}

[[nodiscard]] const char* ThermalStatusName(const std::int32_t status) noexcept {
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

}  // namespace

std::int32_t ThermalSessionTracker::NormalizeStatus(const std::int32_t status) noexcept {
    return (status >= -1 && status <= 6) ? status : -1;
}

void ThermalSessionTracker::Reset(
    const std::int32_t thermal_status,
    const std::uint64_t elapsed_realtime_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = {};
    state_.current_thermal_status = NormalizeStatus(thermal_status);
    state_.initialized = true;
    last_observation_ms_ = elapsed_realtime_ms;
}

void ThermalSessionTracker::AccumulateUntil(const std::uint64_t elapsed_realtime_ms) noexcept {
    const std::uint64_t safe_now = elapsed_realtime_ms < last_observation_ms_
        ? last_observation_ms_ : elapsed_realtime_ms;
    const std::uint64_t delta = safe_now - last_observation_ms_;
    state_.monitored_duration_ms = SaturatingAdd(state_.monitored_duration_ms, delta);

    if (state_.current_thermal_status >= 2) {
        state_.moderate_or_worse_duration_ms = SaturatingAdd(
            state_.moderate_or_worse_duration_ms, delta);
    }
    if (state_.current_thermal_status >= 3) {
        state_.severe_or_worse_duration_ms = SaturatingAdd(
            state_.severe_or_worse_duration_ms, delta);
    }
    last_observation_ms_ = safe_now;
}

void ThermalSessionTracker::Update(
    const std::int32_t thermal_status,
    const std::uint64_t elapsed_realtime_ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!state_.initialized) {
        state_ = {};
        state_.current_thermal_status = NormalizeStatus(thermal_status);
        state_.initialized = true;
        last_observation_ms_ = elapsed_realtime_ms;
        return;
    }

    AccumulateUntil(elapsed_realtime_ms);
    state_.current_thermal_status = NormalizeStatus(thermal_status);
}

ThermalSessionSnapshot ThermalSessionTracker::Snapshot(
    const std::uint64_t elapsed_realtime_ms) const {
    std::lock_guard<std::mutex> lock(mutex_);
    ThermalSessionSnapshot snapshot = state_;
    if (!snapshot.initialized || elapsed_realtime_ms < last_observation_ms_) {
        return snapshot;
    }

    const std::uint64_t delta = elapsed_realtime_ms - last_observation_ms_;
    snapshot.monitored_duration_ms = SaturatingAdd(snapshot.monitored_duration_ms, delta);
    if (snapshot.current_thermal_status >= 2) {
        snapshot.moderate_or_worse_duration_ms = SaturatingAdd(
            snapshot.moderate_or_worse_duration_ms, delta);
    }
    if (snapshot.current_thermal_status >= 3) {
        snapshot.severe_or_worse_duration_ms = SaturatingAdd(
            snapshot.severe_or_worse_duration_ms, delta);
    }
    return snapshot;
}

std::string FormatThermalSessionReport(const ThermalSessionSnapshot& snapshot) {
    std::ostringstream report;
    report << "THERMAL MONITOR (foreground session)"
           << "\nCurrent Android thermal status: " << ThermalStatusName(snapshot.current_thermal_status)
           << "\nMonitored duration: " << FormatDuration(snapshot.monitored_duration_ms)
           << "\nModerate-or-worse exposure: " << FormatDuration(snapshot.moderate_or_worse_duration_ms)
           << "\nSevere-or-worse exposure: " << FormatDuration(snapshot.severe_or_worse_duration_ms)
           << "\nInterpretation: system thermal-status exposure only; not CPU temperature, clock speed, or FPS.";
    return report.str();
}

}  // namespace aot::hardware
