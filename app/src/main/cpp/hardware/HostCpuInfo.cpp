#include "HostCpuInfo.h"

#include <algorithm>
#include <cerrno>
#include <sstream>
#include <thread>

#if defined(__linux__) || defined(__ANDROID__)
#include <sys/auxv.h>
#include <unistd.h>
#endif

namespace aot::hardware {
namespace {

constexpr std::uint64_t kArm64HwcapAsimd = 1ULL << 1U;
constexpr std::uint64_t kArm64HwcapAes = 1ULL << 3U;
constexpr std::uint64_t kArm64HwcapCrc32 = 1ULL << 7U;
constexpr std::uint64_t kArm64HwcapAtomics = 1ULL << 8U;
constexpr std::uint64_t kArm32HwcapNeon = 1ULL << 12U;
constexpr std::uint32_t kGuestCpuCoreCount = 4U;

[[nodiscard]] std::uint32_t GetOnlineLogicalCpuCount() noexcept {
#if defined(__linux__) || defined(__ANDROID__)
    const long count = sysconf(_SC_NPROCESSORS_ONLN);
    if (count > 0) {
        const auto unsigned_count = static_cast<unsigned long>(count);
        return static_cast<std::uint32_t>(std::min<unsigned long>(
            unsigned_count, 0xFFFFFFFFUL));
    }
#endif
    const unsigned int fallback = std::thread::hardware_concurrency();
    return fallback == 0U ? 1U : static_cast<std::uint32_t>(fallback);
}

}  // namespace

HostCpuInfo BuildHostCpuInfo(const HostCpuProbe& probe) noexcept {
    HostCpuInfo info{};
    info.architecture = probe.architecture;
    info.online_logical_cpu_count = std::max(1U, probe.online_logical_cpu_count);
    info.recommended_worker_limit = std::min(info.online_logical_cpu_count, kGuestCpuCoreCount);
    info.hardware_capabilities_available = probe.hwcap_available;

    if (!probe.hwcap_available) {
        return info;
    }

    if (probe.architecture == HostArchitecture::Arm64) {
        info.neon_or_asimd = (probe.hwcap & kArm64HwcapAsimd) != 0U;
        info.aes_instructions = (probe.hwcap & kArm64HwcapAes) != 0U;
        info.crc32_instructions = (probe.hwcap & kArm64HwcapCrc32) != 0U;
        info.lse_atomics = (probe.hwcap & kArm64HwcapAtomics) != 0U;
    } else if (probe.architecture == HostArchitecture::Arm32) {
        info.neon_or_asimd = (probe.hwcap & kArm32HwcapNeon) != 0U;
    }

    return info;
}

HostCpuProbe ProbeHostCpu() noexcept {
    HostCpuProbe probe{};

#if defined(__aarch64__) || defined(_M_ARM64)
    probe.architecture = HostArchitecture::Arm64;
#elif defined(__arm__) || defined(_M_ARM)
    probe.architecture = HostArchitecture::Arm32;
#elif defined(__x86_64__) || defined(_M_X64)
    probe.architecture = HostArchitecture::X86_64;
#elif defined(__i386__) || defined(_M_IX86)
    probe.architecture = HostArchitecture::X86;
#else
    probe.architecture = HostArchitecture::Unknown;
#endif

    probe.online_logical_cpu_count = GetOnlineLogicalCpuCount();

#if defined(__linux__) || defined(__ANDROID__)
#if defined(AT_HWCAP)
    if (probe.architecture == HostArchitecture::Arm64 || probe.architecture == HostArchitecture::Arm32) {
        errno = 0;
        const unsigned long capabilities = getauxval(AT_HWCAP);
        if (capabilities != 0UL || errno == 0) {
            probe.hwcap = static_cast<std::uint64_t>(capabilities);
            probe.hwcap_available = true;
        }
    }
#endif
#endif

    return probe;
}

HostCpuInfo DetectHostCpuInfo() noexcept {
    return BuildHostCpuInfo(ProbeHostCpu());
}

const char* GetHostArchitectureName(const HostArchitecture architecture) noexcept {
    switch (architecture) {
        case HostArchitecture::Arm32: return "ARM 32-bit";
        case HostArchitecture::Arm64: return "ARM64 / AArch64";
        case HostArchitecture::X86: return "x86 32-bit";
        case HostArchitecture::X86_64: return "x86_64";
        case HostArchitecture::Unknown:
        default: return "Unknown";
    }
}

std::string FormatHostCpuInfoReport(const HostCpuInfo& info) {
    std::ostringstream report;
    report << "Architecture: " << GetHostArchitectureName(info.architecture)
           << "\nOnline logical CPUs: " << info.online_logical_cpu_count
           << "\nARM NEON / ASIMD: ";

    if (info.architecture != HostArchitecture::Arm32 && info.architecture != HostArchitecture::Arm64) {
        report << "not applicable";
    } else if (!info.hardware_capabilities_available) {
        report << "not reported by the operating system";
    } else {
        report << (info.neon_or_asimd ? "detected" : "not detected");
    }

    if (info.architecture == HostArchitecture::Arm64) {
        const char* unavailable = "unknown";
        report << "\nARM AES: "
               << (info.hardware_capabilities_available ? (info.aes_instructions ? "detected" : "not detected") : unavailable)
               << "\nARM CRC32: "
               << (info.hardware_capabilities_available ? (info.crc32_instructions ? "detected" : "not detected") : unavailable)
               << "\nARM LSE atomics: "
               << (info.hardware_capabilities_available ? (info.lse_atomics ? "detected" : "not detected") : unavailable);
    }

    report << "\nAdvisory worker limit: " << info.recommended_worker_limit
           << " (maximum 4 guest CPU workers)"
           << "\nCPU affinity: not forced; Android scheduler retains control"
           << "\nSoC model matching: not used; runtime ISA capabilities are used";
    return report.str();
}

}  // namespace aot::hardware
