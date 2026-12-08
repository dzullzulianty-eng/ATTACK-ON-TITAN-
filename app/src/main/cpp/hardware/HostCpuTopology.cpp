#include "HostCpuTopology.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <limits>
#include <string>
#include <system_error>
#include <utility>

#if defined(__linux__) || defined(__ANDROID__)
#include <unistd.h>
#endif

namespace aot::hardware {
namespace {

constexpr std::uint32_t kMaximumLogicalCpuId = 255U;
constexpr std::size_t kMaximumCpuListLength = 2048U;
constexpr std::uint64_t kHighCapacityThresholdPercent = 95ULL;
constexpr char kOnlineCpuListPath[] = "/sys/devices/system/cpu/online";

[[nodiscard]] std::string_view TrimWhitespace(std::string_view value) noexcept {
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front())) != 0) {
        value.remove_prefix(1U);
    }
    while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())) != 0) {
        value.remove_suffix(1U);
    }
    return value;
}

[[nodiscard]] bool ParseUnsigned(
    const std::string_view value,
    std::uint32_t& destination) noexcept {
    const std::string_view trimmed = TrimWhitespace(value);
    if (trimmed.empty()) return false;

    std::uint64_t parsed = 0U;
    const auto result = std::from_chars(trimmed.data(), trimmed.data() + trimmed.size(), parsed, 10);
    if (result.ec != std::errc{} || result.ptr != trimmed.data() + trimmed.size() ||
        parsed == 0U || parsed > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    destination = static_cast<std::uint32_t>(parsed);
    return true;
}

[[nodiscard]] bool ParseSigned(
    const std::string_view value,
    std::int32_t& destination) noexcept {
    const std::string_view trimmed = TrimWhitespace(value);
    if (trimmed.empty()) return false;

    std::int64_t parsed = 0;
    const auto result = std::from_chars(trimmed.data(), trimmed.data() + trimmed.size(), parsed, 10);
    if (result.ec != std::errc{} || result.ptr != trimmed.data() + trimmed.size() ||
        parsed < std::numeric_limits<std::int32_t>::min() ||
        parsed > std::numeric_limits<std::int32_t>::max()) {
        return false;
    }
    destination = static_cast<std::int32_t>(parsed);
    return true;
}

[[nodiscard]] bool ReadUnsignedFile(
    const std::string& path,
    std::uint32_t& value) {
    std::ifstream input(path);
    if (!input) return false;
    std::string contents;
    if (!std::getline(input, contents)) return false;
    return ParseUnsigned(contents, value);
}

[[nodiscard]] bool ReadSignedFile(
    const std::string& path,
    std::int32_t& value) {
    std::ifstream input(path);
    if (!input) return false;
    std::string contents;
    if (!std::getline(input, contents)) return false;
    return ParseSigned(contents, value);
}

[[nodiscard]] std::string MakeCpuPath(
    const std::uint32_t logical_id,
    const char* suffix) {
    return "/sys/devices/system/cpu/cpu" + std::to_string(logical_id) + "/" + suffix;
}

}  // namespace

bool ParseOnlineCpuList(
    const std::string_view input,
    std::vector<std::uint32_t>& cpu_ids) {
    cpu_ids.clear();
    const std::string_view text = TrimWhitespace(input);
    if (text.empty() || text.size() > kMaximumCpuListLength) return false;

    std::vector<std::uint32_t> parsed_cpu_ids;
    std::size_t position = 0U;
    while (position < text.size()) {
        const std::size_t start_position = position;
        while (position < text.size() && std::isdigit(static_cast<unsigned char>(text[position])) != 0) {
            ++position;
        }
        if (position == start_position) return false;

        std::uint32_t first = 0U;
        const auto first_result = std::from_chars(
            text.data() + start_position, text.data() + position, first, 10);
        if (first_result.ec != std::errc{} || first > kMaximumLogicalCpuId) return false;

        std::uint32_t last = first;
        if (position < text.size() && text[position] == '-') {
            ++position;
            const std::size_t end_position = position;
            while (position < text.size() && std::isdigit(static_cast<unsigned char>(text[position])) != 0) {
                ++position;
            }
            if (position == end_position) return false;
            const auto last_result = std::from_chars(
                text.data() + end_position, text.data() + position, last, 10);
            if (last_result.ec != std::errc{} || last < first || last > kMaximumLogicalCpuId) return false;
        }

        for (std::uint32_t cpu = first; cpu <= last; ++cpu) {
            parsed_cpu_ids.push_back(cpu);
        }

        if (position == text.size()) break;
        if (text[position] != ',') return false;
        ++position;
        if (position == text.size()) return false;
    }

    std::sort(parsed_cpu_ids.begin(), parsed_cpu_ids.end());
    if (std::adjacent_find(parsed_cpu_ids.begin(), parsed_cpu_ids.end()) != parsed_cpu_ids.end()) {
        return false;
    }
    cpu_ids = std::move(parsed_cpu_ids);
    return !cpu_ids.empty();
}

HostCpuTopology BuildHostCpuTopology(const HostCpuTopologyProbe& probe) {
    HostCpuTopology topology{};
    topology.online_logical_cpu_count = std::max(1U, probe.online_logical_cpu_count);
    topology.online_cpu_list_available = probe.online_cpu_list_available;
    topology.sampled_core_count = static_cast<std::uint32_t>(std::min<std::size_t>(
        probe.online_cores.size(), std::numeric_limits<std::uint32_t>::max()));

    if (!probe.online_cpu_list_available || probe.online_cores.empty() ||
        probe.online_cores.size() != topology.online_logical_cpu_count ||
        probe.online_cores.size() > static_cast<std::size_t>(kMaximumLogicalCpuId + 1U)) {
        return topology;
    }

    std::vector<std::uint32_t> capacities;
    std::vector<std::int32_t> cluster_ids;
    capacities.reserve(probe.online_cores.size());
    cluster_ids.reserve(probe.online_cores.size());

    std::vector<std::uint32_t> logical_ids;
    logical_ids.reserve(probe.online_cores.size());
    for (const CpuCoreTopologyProbe& core : probe.online_cores) {
        logical_ids.push_back(core.logical_id);
        if (core.capacity_available && core.capacity > 0U) {
            capacities.push_back(core.capacity);
        }
        if (core.cluster_id_available && core.cluster_id >= 0) {
            cluster_ids.push_back(core.cluster_id);
        }
    }

    std::sort(logical_ids.begin(), logical_ids.end());
    if (std::adjacent_find(logical_ids.begin(), logical_ids.end()) != logical_ids.end()) {
        topology.online_cpu_list_available = false;
        return topology;
    }

    topology.capacity_data_core_count = static_cast<std::uint32_t>(capacities.size());
    topology.cluster_data_core_count = static_cast<std::uint32_t>(cluster_ids.size());
    topology.capacity_data_complete = capacities.size() == probe.online_cores.size();
    topology.cluster_data_complete = cluster_ids.size() == probe.online_cores.size();

    if (topology.cluster_data_complete) {
        std::sort(cluster_ids.begin(), cluster_ids.end());
        cluster_ids.erase(std::unique(cluster_ids.begin(), cluster_ids.end()), cluster_ids.end());
        topology.cluster_count = static_cast<std::uint32_t>(cluster_ids.size());
    }

    if (!topology.capacity_data_complete) return topology;

    std::sort(capacities.begin(), capacities.end());
    topology.minimum_capacity = capacities.front();
    topology.maximum_capacity = capacities.back();
    capacities.erase(std::unique(capacities.begin(), capacities.end()), capacities.end());
    topology.capacity_class_count = static_cast<std::uint32_t>(capacities.size());

    const std::uint64_t minimum = topology.minimum_capacity;
    const std::uint64_t maximum = topology.maximum_capacity;
    topology.minimum_to_maximum_capacity_percent = static_cast<std::uint32_t>(
        (minimum * 100ULL) / maximum);
    topology.heterogeneous_capacity_detected =
        (minimum * 100ULL) < (maximum * kHighCapacityThresholdPercent);

    if (topology.heterogeneous_capacity_detected) {
        const std::uint64_t high_threshold = maximum * kHighCapacityThresholdPercent;
        for (const CpuCoreTopologyProbe& core : probe.online_cores) {
            if (static_cast<std::uint64_t>(core.capacity) * 100ULL >= high_threshold) {
                ++topology.high_capacity_logical_cpu_count;
            }
        }
        topology.lower_capacity_logical_cpu_count =
            topology.online_logical_cpu_count - topology.high_capacity_logical_cpu_count;
    } else {
        topology.high_capacity_logical_cpu_count = topology.online_logical_cpu_count;
        topology.lower_capacity_logical_cpu_count = 0U;
    }

    return topology;
}

HostCpuTopologyProbe ProbeHostCpuTopology() {
    HostCpuTopologyProbe probe{};

    std::ifstream online_file(kOnlineCpuListPath);
    std::string online_text;
    std::vector<std::uint32_t> online_cpu_ids;
    if (!online_file || !std::getline(online_file, online_text) ||
        !ParseOnlineCpuList(online_text, online_cpu_ids)) {
#if defined(__linux__) || defined(__ANDROID__)
        const long online_count = sysconf(_SC_NPROCESSORS_ONLN);
        if (online_count > 0L) {
            probe.online_logical_cpu_count = static_cast<std::uint32_t>(std::min<long>(
                online_count, static_cast<long>(kMaximumLogicalCpuId + 1U)));
        }
#endif
        return probe;
    }

    probe.online_cpu_list_available = true;
    probe.online_logical_cpu_count = static_cast<std::uint32_t>(online_cpu_ids.size());
    probe.online_cores.reserve(online_cpu_ids.size());
    for (const std::uint32_t logical_id : online_cpu_ids) {
        CpuCoreTopologyProbe core{};
        core.logical_id = logical_id;
        core.capacity_available = ReadUnsignedFile(
            MakeCpuPath(logical_id, "cpu_capacity"), core.capacity);
        core.cluster_id_available = ReadSignedFile(
            MakeCpuPath(logical_id, "topology/cluster_id"), core.cluster_id);
        probe.online_cores.push_back(core);
    }
    return probe;
}

HostCpuTopology DetectHostCpuTopology() {
    return BuildHostCpuTopology(ProbeHostCpuTopology());
}

std::string FormatHostCpuTopologyReport(const HostCpuTopology& topology) {
    std::string report;
    report.reserve(512U);
    report += "Online logical CPUs: " + std::to_string(topology.online_logical_cpu_count);
    report += "\nOnline CPU list: ";
    report += topology.online_cpu_list_available ? "readable" : "unavailable; fallback count only";
    report += "\nCPU capacity samples: " + std::to_string(topology.capacity_data_core_count) +
        " / " + std::to_string(topology.online_logical_cpu_count);
    report += "\nCPU capacity data: ";
    report += topology.capacity_data_complete ? "complete" : "unavailable or partial";
    report += "\nCluster ID samples: " + std::to_string(topology.cluster_data_core_count) +
        " / " + std::to_string(topology.online_logical_cpu_count);

    if (topology.capacity_data_complete) {
        report += "\nCapacity classes: " + std::to_string(topology.capacity_class_count);
        report += "\nRelative capacity range: " + std::to_string(topology.minimum_to_maximum_capacity_percent) +
            "% minimum-to-maximum";
        report += "\nHigh-capacity logical CPUs: " + std::to_string(topology.high_capacity_logical_cpu_count);
        report += "\nLower-capacity logical CPUs: " + std::to_string(topology.lower_capacity_logical_cpu_count);
        report += "\nHeterogeneous CPU capacity: ";
        report += topology.heterogeneous_capacity_detected ? "detected" : "not detected";
    } else {
        report += "\nHigh/lower-capacity grouping: unknown; no core-class assumptions applied";
    }

    report += "\nCPU cluster topology: ";
    if (topology.cluster_data_complete) {
        report += std::to_string(topology.cluster_count) + " cluster IDs exposed by the kernel";
    } else {
        report += "not fully exposed by the kernel";
    }
    report += "\nCPU model matching: not used";
    report += "\nCPU affinity: not forced; Android scheduler retains control";
    return report;
}

}  // namespace aot::hardware
