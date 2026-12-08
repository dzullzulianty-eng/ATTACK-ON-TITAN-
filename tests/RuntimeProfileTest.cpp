#include "RuntimeProfile.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

namespace {

bool Check(const bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

aot::hardware::RuntimeEnvironment MakeArm64Environment(
    const std::uint32_t cores,
    const std::uint64_t total_ram_gib,
    const std::uint64_t available_ram_mib) {
    using namespace aot::hardware;
    RuntimeEnvironment environment{};
    environment.cpu = BuildHostCpuInfo({
        HostArchitecture::Arm64, cores, (1ULL << 1U), true
    });
    environment.total_memory_bytes = total_ram_gib * 1024ULL * 1024ULL * 1024ULL;
    environment.available_memory_bytes = available_ram_mib * 1024ULL * 1024ULL;
    environment.thermal_status = 0;
    return environment;
}

}  // namespace

int main() {
    using namespace aot::hardware;

    // Explicit user presets on a healthy 8-core, 8 GiB ARM64 host.
    const auto healthy = MakeArm64Environment(8U, 8U, 4096U);
    const auto automatic = BuildRuntimePerformanceProfile(healthy, PerformancePreset::Automatic);
    const auto compatibility = BuildRuntimePerformanceProfile(healthy, PerformancePreset::Compatibility);
    const auto balanced = BuildRuntimePerformanceProfile(healthy, PerformancePreset::Balanced);
    const auto performance = BuildRuntimePerformanceProfile(healthy, PerformancePreset::Performance);
    const auto saver = BuildRuntimePerformanceProfile(healthy, PerformancePreset::BatterySaver);

    if (!Check(automatic.effective == PerformancePreset::Balanced,
               "automatic chooses Balanced on a capable, healthy host")) return EXIT_FAILURE;
    if (!Check(compatibility.effective == PerformancePreset::Compatibility &&
               compatibility.render_scale_percent == 50U &&
               compatibility.texture_cache_budget_mib == 64U,
               "Compatibility selects conservative resource budgets")) return EXIT_FAILURE;
    if (!Check(balanced.effective == PerformancePreset::Balanced &&
               balanced.render_scale_percent == 75U &&
               balanced.texture_cache_budget_mib == 128U,
               "Balanced selects middle resource budgets")) return EXIT_FAILURE;
    if (!Check(performance.effective == PerformancePreset::Performance &&
               performance.render_scale_percent == 100U &&
               performance.texture_cache_budget_mib == 192U,
               "Performance is available only when its resource requirements are met")) return EXIT_FAILURE;
    if (!Check(saver.effective == PerformancePreset::BatterySaver &&
               saver.target_frame_rate == 20U &&
               saver.advisory_background_worker_limit == 1U,
               "Battery Saver selects low-power recommendations")) return EXIT_FAILURE;

    // Target class: eight-core Helio-class hosts can use the same adaptive policy
    // without hard-coded SoC model strings. Memory and live constraints matter.
    const auto g88_4gb = MakeArm64Environment(8U, 4U, 1800U);
    const auto g100_8gb = MakeArm64Environment(8U, 8U, 3600U);
    if (!Check(BuildRuntimePerformanceProfile(g88_4gb, PerformancePreset::Automatic).effective ==
               PerformancePreset::Balanced,
               "four-GiB ARM64 configuration can choose Balanced when memory is available")) return EXIT_FAILURE;
    if (!Check(BuildRuntimePerformanceProfile(g100_8gb, PerformancePreset::Automatic).effective ==
               PerformancePreset::Balanced,
               "eight-GiB ARM64 configuration chooses safe automatic Balanced")) return EXIT_FAILURE;

    // Low available memory and Android's low-memory signal override aggressive settings.
    auto low_available = healthy;
    low_available.available_memory_bytes = 500ULL * 1024ULL * 1024ULL;
    const auto low_available_profile =
        BuildRuntimePerformanceProfile(low_available, PerformancePreset::Performance);
    if (!Check(low_available_profile.effective == PerformancePreset::Compatibility &&
               low_available_profile.memory_safety_override,
               "critical available-memory pressure overrides Performance")) return EXIT_FAILURE;

    auto low_memory = healthy;
    low_memory.low_memory = true;
    const auto low_memory_profile =
        BuildRuntimePerformanceProfile(low_memory, PerformancePreset::Balanced);
    if (!Check(low_memory_profile.effective == PerformancePreset::Compatibility,
               "Android lowMemory signal downgrades Balanced")) return EXIT_FAILURE;

    auto low_ram = healthy;
    low_ram.low_ram_device = true;
    if (!Check(BuildRuntimePerformanceProfile(low_ram, PerformancePreset::Performance).effective ==
               PerformancePreset::Compatibility,
               "Android low-RAM device flag disables aggressive profiles")) return EXIT_FAILURE;

    // Android PowerManager thermal constants: NONE=0, LIGHT=1, MODERATE=2, SEVERE=3,
    // CRITICAL=4, EMERGENCY=5, SHUTDOWN=6.
    auto moderate_thermal = healthy;
    moderate_thermal.thermal_status = 2;
    if (!Check(BuildRuntimePerformanceProfile(moderate_thermal, PerformancePreset::Performance).effective ==
               PerformancePreset::Compatibility,
               "moderate thermal throttling reduces profile to Compatibility")) return EXIT_FAILURE;

    auto severe_thermal = healthy;
    severe_thermal.thermal_status = 3;
    const auto severe_profile =
        BuildRuntimePerformanceProfile(severe_thermal, PerformancePreset::Performance);
    if (!Check(severe_profile.effective == PerformancePreset::BatterySaver &&
               severe_profile.thermal_safety_override,
               "severe thermal throttling forces Battery Saver")) return EXIT_FAILURE;

    auto recovered_thermal = healthy;
    recovered_thermal.thermal_status = 1;
    if (!Check(BuildRuntimePerformanceProfile(
                   recovered_thermal, PerformancePreset::Performance).effective ==
                   PerformancePreset::Performance,
               "profile can recover after thermal state returns to Light")) return EXIT_FAILURE;

    auto critical_thermal = healthy;
    critical_thermal.thermal_status = 4;
    if (!Check(BuildRuntimePerformanceProfile(critical_thermal, PerformancePreset::Balanced).effective ==
               PerformancePreset::BatterySaver,
               "critical thermal status forces Battery Saver")) return EXIT_FAILURE;

    auto power_save = healthy;
    power_save.power_save_mode = true;
    if (!Check(BuildRuntimePerformanceProfile(power_save, PerformancePreset::Performance).effective ==
               PerformancePreset::BatterySaver,
               "Android power-save mode overrides Performance")) return EXIT_FAILURE;

    // Conservative handling when memory/CPU information is missing or unsupported.
    RuntimeEnvironment unknown{};
    unknown.cpu.architecture = HostArchitecture::Unknown;
    unknown.cpu.online_logical_cpu_count = 0U;
    unknown.thermal_status = -1;
    if (!Check(BuildRuntimePerformanceProfile(unknown, PerformancePreset::Automatic).effective ==
               PerformancePreset::Compatibility,
               "unknown host capability information defaults to Compatibility")) return EXIT_FAILURE;

    auto non_arm = healthy;
    non_arm.cpu.architecture = HostArchitecture::X86_64;
    if (!Check(BuildRuntimePerformanceProfile(non_arm, PerformancePreset::Performance).effective ==
               PerformancePreset::Compatibility,
               "non-ARM host does not receive an ARM64-tuned profile")) return EXIT_FAILURE;

    auto modest_cpu = MakeArm64Environment(4U, 8U, 4096U);
    if (!Check(BuildRuntimePerformanceProfile(modest_cpu, PerformancePreset::Performance).effective ==
               PerformancePreset::Compatibility,
               "four-logical-CPU host cannot request the Performance profile")) return EXIT_FAILURE;

    auto mid_cpu = MakeArm64Environment(6U, 6U, 2048U);
    if (!Check(BuildRuntimePerformanceProfile(mid_cpu, PerformancePreset::Performance).effective ==
               PerformancePreset::Balanced,
               "host meeting Balanced but not Performance requirements downgrades cleanly")) return EXIT_FAILURE;

    auto invalid_memory = healthy;
    invalid_memory.available_memory_bytes = invalid_memory.total_memory_bytes * 2U;
    const auto report_profile = BuildRuntimePerformanceProfile(invalid_memory, PerformancePreset::Balanced);
    const std::string report = FormatRuntimePerformanceProfile(invalid_memory, report_profile);
    if (!Check(report.find("Available RAM: 8192 MiB") != std::string::npos,
               "report clamps available memory to total system memory")) return EXIT_FAILURE;
    if (!Check(report.find("configuration preview only") != std::string::npos,
               "report discloses that runtime subsystems are not connected")) return EXIT_FAILURE;

    auto sustained_supported = healthy;
    sustained_supported.sustained_performance_mode_info_available = true;
    sustained_supported.sustained_performance_mode_supported = true;
    const auto sustained_report = FormatRuntimePerformanceProfile(
        sustained_supported,
        BuildRuntimePerformanceProfile(sustained_supported, PerformancePreset::Balanced));
    if (!Check(sustained_report.find("Sustained Performance Mode support: supported") != std::string::npos,
               "report displays supported sustained-performance capability")) return EXIT_FAILURE;
    if (!Check(sustained_report.find("request: not enabled") != std::string::npos,
               "profile preview does not enable sustained mode automatically")) return EXIT_FAILURE;

    auto sustained_unsupported = healthy;
    sustained_unsupported.sustained_performance_mode_info_available = true;
    sustained_unsupported.sustained_performance_mode_supported = false;
    const auto unsupported_report = FormatRuntimePerformanceProfile(
        sustained_unsupported,
        BuildRuntimePerformanceProfile(sustained_unsupported, PerformancePreset::Balanced));
    if (!Check(unsupported_report.find("Sustained Performance Mode support: not supported") != std::string::npos,
               "report distinguishes unsupported sustained-performance capability")) return EXIT_FAILURE;

    auto sustained_unknown = healthy;
    const auto unknown_sustained_report = FormatRuntimePerformanceProfile(
        sustained_unknown,
        BuildRuntimePerformanceProfile(sustained_unknown, PerformancePreset::Balanced));
    if (!Check(unknown_sustained_report.find("Sustained Performance Mode support: not reported") != std::string::npos,
               "missing sustained-performance capability remains unknown")) return EXIT_FAILURE;

    if (!Check(ParsePerformancePreset(0) == PerformancePreset::Automatic &&
               ParsePerformancePreset(4) == PerformancePreset::BatterySaver &&
               ParsePerformancePreset(99) == PerformancePreset::Automatic,
               "preset parser safely handles valid and invalid values")) return EXIT_FAILURE;

    std::cout << "Runtime profile tests passed: all presets, memory pressure, power-save, thermal overrides, CPU capability, and safe fallback.\n";
    return EXIT_SUCCESS;
}
