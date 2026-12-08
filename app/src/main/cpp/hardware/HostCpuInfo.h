#pragma once

#include <cstdint>
#include <string>

namespace aot::hardware {

enum class HostArchitecture : std::uint8_t {
    Unknown,
    Arm32,
    Arm64,
    X86,
    X86_64,
};

struct HostCpuProbe {
    HostArchitecture architecture{HostArchitecture::Unknown};
    std::uint32_t online_logical_cpu_count{1};
    std::uint64_t hwcap{0};
    bool hwcap_available{false};
};

struct HostCpuInfo {
    HostArchitecture architecture{HostArchitecture::Unknown};
    std::uint32_t online_logical_cpu_count{1};
    std::uint32_t recommended_worker_limit{1};
    bool hardware_capabilities_available{false};
    bool neon_or_asimd{false};
    bool aes_instructions{false};
    bool crc32_instructions{false};
    bool lse_atomics{false};
};

[[nodiscard]] HostCpuInfo BuildHostCpuInfo(const HostCpuProbe& probe) noexcept;
[[nodiscard]] HostCpuProbe ProbeHostCpu() noexcept;
[[nodiscard]] HostCpuInfo DetectHostCpuInfo() noexcept;
[[nodiscard]] const char* GetHostArchitectureName(HostArchitecture architecture) noexcept;
[[nodiscard]] std::string FormatHostCpuInfoReport(const HostCpuInfo& info);

}  // namespace aot::hardware
