#include "ThermalSession.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

namespace {

bool Check(const bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main() {
    using aot::hardware::ThermalSessionTracker;

    ThermalSessionTracker tracker;
    tracker.Reset(0, 1000U);
    tracker.Update(2, 5000U);
    tracker.Update(3, 9000U);
    tracker.Update(1, 12000U);
    auto snapshot = tracker.Snapshot(15000U);

    if (!Check(snapshot.current_thermal_status == 1,
               "latest thermal state is retained")) return EXIT_FAILURE;
    if (!Check(snapshot.monitored_duration_ms == 14000U,
               "all elapsed foreground time is accumulated")) return EXIT_FAILURE;
    if (!Check(snapshot.moderate_or_worse_duration_ms == 7000U,
               "moderate and severe exposure intervals are accumulated")) return EXIT_FAILURE;
    if (!Check(snapshot.severe_or_worse_duration_ms == 3000U,
               "severe exposure interval is accumulated separately")) return EXIT_FAILURE;

    const std::string report = aot::hardware::FormatThermalSessionReport(snapshot);
    if (!Check(report.find("Moderate-or-worse exposure: 00:00:07") != std::string::npos,
               "report formats thermal exposure durations")) return EXIT_FAILURE;
    if (!Check(report.find("not CPU temperature, clock speed, or FPS") != std::string::npos,
               "report discloses measurement limits")) return EXIT_FAILURE;

    tracker.Reset(-1, 20000U);
    tracker.Update(8, 25000U);
    snapshot = tracker.Snapshot(30000U);
    if (!Check(snapshot.current_thermal_status == -1 &&
               snapshot.moderate_or_worse_duration_ms == 0U,
               "unknown or out-of-range thermal states are not counted as throttling")) return EXIT_FAILURE;

    tracker.Reset(3, 40000U);
    snapshot = tracker.Snapshot(39000U);
    if (!Check(snapshot.monitored_duration_ms == 0U,
               "monotonic clock rollback cannot produce negative duration")) return EXIT_FAILURE;
    tracker.Update(3, 45000U);
    snapshot = tracker.Snapshot(50000U);
    if (!Check(snapshot.severe_or_worse_duration_ms == 10000U,
               "severe duration remains correct after a stale timestamp")) return EXIT_FAILURE;

    tracker.Reset(4, 100U);
    snapshot = tracker.Snapshot(std::numeric_limits<std::uint64_t>::max());
    if (!Check(snapshot.monitored_duration_ms == std::numeric_limits<std::uint64_t>::max() - 100U,
               "large durations are accumulated without overflow")) return EXIT_FAILURE;

    std::cout << "Thermal session tests passed: interval accounting, status normalization, clock rollback, formatting, and overflow safety.\n";
    return EXIT_SUCCESS;
}
