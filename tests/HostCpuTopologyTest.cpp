#include "HostCpuTopology.h"
#include "RuntimeProfile.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool Check(const bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

aot::hardware::HostCpuTopologyProbe MakeAsymmetricProbe() {
    using namespace aot::hardware;
    HostCpuTopologyProbe probe{};
    probe.online_logical_cpu_count = 8U;
    probe.online_cpu_list_available = true;
    for (std::uint32_t cpu = 0U; cpu < 8U; ++cpu) {
        CpuCoreTopologyProbe core{};
        core.logical_id = cpu;
        core.capacity = cpu < 2U ? 1024U : 512U;
        core.cluster_id = cpu < 2U ? 0 : 1;
        core.capacity_available = true;
        core.cluster_id_available = true;
        probe.online_cores.push_back(core);
    }
    return probe;
}

aot::hardware::RuntimeEnvironment MakePerformanceEnvironment() {
    using namespace aot::hardware;
    RuntimeEnvironment environment{};
    environment.cpu = BuildHostCpuInfo({HostArchitecture::Arm64, 8U, 1ULL << 1U, true});
    environment.total_memory_bytes = 8ULL * 1024ULL * 1024ULL * 1024ULL;
    environment.available_memory_bytes = 4096ULL * 1024ULL * 1024ULL;
    environment.thermal_status = 0;
    return environment;
}

}  // namespace

int main() {
    using namespace aot::hardware;

    std::vector<std::uint32_t> parsed_ids;
    if (!Check(ParseOnlineCpuList("0-1,3,5-7\n", parsed_ids),
               "valid Linux CPU list parses")) return EXIT_FAILURE;
    if (!Check(parsed_ids == std::vector<std::uint32_t>({0U, 1U, 3U, 5U, 6U, 7U}),
               "CPU-list parser expands ranges and standalone IDs")) return EXIT_FAILURE;
    if (!Check(!ParseOnlineCpuList("0-1,1", parsed_ids) && parsed_ids.empty(),
               "overlapping CPU-list entries are rejected without partial output")) return EXIT_FAILURE;
    if (!Check(!ParseOnlineCpuList("0-256", parsed_ids),
               "CPU-list IDs beyond the bounded scan range are rejected")) return EXIT_FAILURE;
    if (!Check(!ParseOnlineCpuList("4-2", parsed_ids),
               "descending CPU-list ranges are rejected")) return EXIT_FAILURE;
    if (!Check(!ParseOnlineCpuList("0-1,", parsed_ids),
               "trailing CPU-list separators are rejected")) return EXIT_FAILURE;

    auto asymmetric_probe = MakeAsymmetricProbe();
    const HostCpuTopology asymmetric = BuildHostCpuTopology(asymmetric_probe);
    if (!Check(asymmetric.capacity_data_complete,
               "complete capacity samples produce a usable topology")) return EXIT_FAILURE;
    if (!Check(asymmetric.heterogeneous_capacity_detected && asymmetric.capacity_class_count == 2U,
               "different kernel capacity classes are detected")) return EXIT_FAILURE;
    if (!Check(asymmetric.high_capacity_logical_cpu_count == 2U &&
               asymmetric.lower_capacity_logical_cpu_count == 6U,
               "high and lower capacity logical CPU groups are counted without SoC guessing")) return EXIT_FAILURE;
    if (!Check(asymmetric.minimum_to_maximum_capacity_percent == 50U,
               "relative CPU capacity ratio is normalized")) return EXIT_FAILURE;
    if (!Check(asymmetric.cluster_data_complete && asymmetric.cluster_count == 2U,
               "kernel cluster IDs are reported when all online CPUs expose them")) return EXIT_FAILURE;

    RuntimeEnvironment performance_environment = MakePerformanceEnvironment();
    performance_environment.topology = asymmetric;
    const RuntimePerformanceProfile tuned = BuildRuntimePerformanceProfile(
        performance_environment, PerformancePreset::Performance);
    if (!Check(tuned.effective == PerformancePreset::Performance,
               "CPU topology does not incorrectly downgrade a memory-qualified preset")) return EXIT_FAILURE;
    if (!Check(tuned.advisory_cpu_intensive_worker_limit == 2U,
               "CPU-intensive concurrency is capped to the detected high-capacity group")) return EXIT_FAILURE;

    auto homogeneous_probe = MakeAsymmetricProbe();
    for (auto& core : homogeneous_probe.online_cores) {
        core.capacity = 1024U;
    }
    const HostCpuTopology homogeneous = BuildHostCpuTopology(homogeneous_probe);
    if (!Check(homogeneous.capacity_data_complete && !homogeneous.heterogeneous_capacity_detected,
               "uniform capacity samples are not misclassified as heterogeneous")) return EXIT_FAILURE;
    if (!Check(homogeneous.high_capacity_logical_cpu_count == 8U &&
               homogeneous.lower_capacity_logical_cpu_count == 0U,
               "uniform hosts keep all online CPUs in the top capacity group")) return EXIT_FAILURE;

    auto partial_probe = MakeAsymmetricProbe();
    partial_probe.online_cores.back().capacity_available = false;
    const HostCpuTopology partial = BuildHostCpuTopology(partial_probe);
    if (!Check(!partial.capacity_data_complete && partial.high_capacity_logical_cpu_count == 0U,
               "partial capacity data never guesses missing core classes")) return EXIT_FAILURE;
    performance_environment.topology = partial;
    const RuntimePerformanceProfile fallback = BuildRuntimePerformanceProfile(
        performance_environment, PerformancePreset::Performance);
    if (!Check(fallback.advisory_cpu_intensive_worker_limit == 3U,
               "missing capacity data preserves preset fallback concurrency")) return EXIT_FAILURE;

    auto invalid_cluster_probe = MakeAsymmetricProbe();
    invalid_cluster_probe.online_cores.back().cluster_id = -1;
    const HostCpuTopology invalid_cluster = BuildHostCpuTopology(invalid_cluster_probe);
    if (!Check(!invalid_cluster.cluster_data_complete,
               "negative cluster sentinel values are treated as unavailable")) return EXIT_FAILURE;

    HostCpuTopologyProbe unavailable{};
    unavailable.online_logical_cpu_count = 8U;
    const HostCpuTopology unknown = BuildHostCpuTopology(unavailable);
    if (!Check(!unknown.online_cpu_list_available && !unknown.capacity_data_complete,
               "unavailable sysfs topology returns explicit unknown state")) return EXIT_FAILURE;

    const std::string report = FormatHostCpuTopologyReport(asymmetric);
    if (!Check(report.find("High-capacity logical CPUs: 2") != std::string::npos,
               "topology report includes capacity grouping")) return EXIT_FAILURE;
    if (!Check(report.find("CPU affinity: not forced") != std::string::npos,
               "topology report confirms no CPU affinity changes")) return EXIT_FAILURE;

    const HostCpuTopology live = DetectHostCpuTopology();
    if (!Check(live.online_logical_cpu_count >= 1U,
               "live topology probe retains a safe logical CPU fallback")) return EXIT_FAILURE;

    std::cout << "Host CPU topology tests passed: strict CPU-list parsing, capacity grouping, cluster reporting, partial-data fallback, and advisory worker ceiling.\n";
    return EXIT_SUCCESS;
}
