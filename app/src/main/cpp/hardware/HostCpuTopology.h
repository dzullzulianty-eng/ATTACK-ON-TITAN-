#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace aot::hardware {

struct CpuCoreTopologyProbe final {
    std::uint32_t logical_id{0U};
    std::uint32_t capacity{0U};
    std::int32_t cluster_id{-1};
    bool capacity_available{false};
    bool cluster_id_available{false};
};

struct HostCpuTopologyProbe final {
    std::uint32_t online_logical_cpu_count{1U};
    bool online_cpu_list_available{false};
    std::vector<CpuCoreTopologyProbe> online_cores;
};

struct HostCpuTopology final {
    std::uint32_t online_logical_cpu_count{1U};
    std::uint32_t sampled_core_count{0U};
    std::uint32_t capacity_data_core_count{0U};
    std::uint32_t cluster_data_core_count{0U};
    std::uint32_t cluster_count{0U};
    std::uint32_t capacity_class_count{0U};
    std::uint32_t high_capacity_logical_cpu_count{0U};
    std::uint32_t lower_capacity_logical_cpu_count{0U};
    std::uint32_t minimum_capacity{0U};
    std::uint32_t maximum_capacity{0U};
    std::uint32_t minimum_to_maximum_capacity_percent{0U};
    bool online_cpu_list_available{false};
    bool capacity_data_complete{false};
    bool cluster_data_complete{false};
    bool heterogeneous_capacity_detected{false};
};

/** Parse Linux cpulist syntax such as "0-3,6,8-9" with strict bounds. */
[[nodiscard]] bool ParseOnlineCpuList(
    std::string_view text,
    std::vector<std::uint32_t>& cpu_ids);

[[nodiscard]] HostCpuTopology BuildHostCpuTopology(const HostCpuTopologyProbe& probe);
[[nodiscard]] HostCpuTopologyProbe ProbeHostCpuTopology();
[[nodiscard]] HostCpuTopology DetectHostCpuTopology();
[[nodiscard]] std::string FormatHostCpuTopologyReport(const HostCpuTopology& topology);

}  // namespace aot::hardware
