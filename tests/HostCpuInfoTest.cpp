#include "HostCpuInfo.h"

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

constexpr std::uint64_t kArm64Asimd = 1ULL << 1U;
constexpr std::uint64_t kArm64Aes = 1ULL << 3U;
constexpr std::uint64_t kArm64Crc32 = 1ULL << 7U;
constexpr std::uint64_t kArm64Atomics = 1ULL << 8U;

}  // namespace

int main() {
    using aot::hardware::BuildHostCpuInfo;
    using aot::hardware::HostArchitecture;

    const auto arm64 = BuildHostCpuInfo({
        HostArchitecture::Arm64, 8U,
        kArm64Asimd | kArm64Aes | kArm64Crc32 | kArm64Atomics, true,
    });
    if (!Check(arm64.neon_or_asimd, "AArch64 ASIMD is detected from HWCAP")) return EXIT_FAILURE;
    if (!Check(arm64.aes_instructions, "AArch64 AES is detected from HWCAP")) return EXIT_FAILURE;
    if (!Check(arm64.crc32_instructions, "AArch64 CRC32 is detected from HWCAP")) return EXIT_FAILURE;
    if (!Check(arm64.lse_atomics, "AArch64 LSE atomics are detected from HWCAP")) return EXIT_FAILURE;
    if (!Check(arm64.recommended_worker_limit == 4U, "worker limit is capped at four guest CPU cores")) return EXIT_FAILURE;

    const auto conservative = BuildHostCpuInfo({HostArchitecture::Arm64, 8U, ~0ULL, false});
    if (!Check(!conservative.neon_or_asimd && !conservative.aes_instructions,
               "unknown HWCAP data never enables speculative optimizations")) return EXIT_FAILURE;
    if (!Check(!conservative.hardware_capabilities_available,
               "unavailable HWCAP is reported accurately")) return EXIT_FAILURE;

    const auto arm32 = BuildHostCpuInfo({HostArchitecture::Arm32, 4U, 1ULL << 12U, true});
    if (!Check(arm32.neon_or_asimd, "ARM32 NEON bit is interpreted separately")) return EXIT_FAILURE;
    if (!Check(!arm32.aes_instructions, "ARM32 does not inherit AArch64 feature bits")) return EXIT_FAILURE;

    const auto x86 = BuildHostCpuInfo({HostArchitecture::X86_64, 12U, ~0ULL, true});
    if (!Check(!x86.neon_or_asimd && !x86.aes_instructions && !x86.crc32_instructions,
               "ARM features are ignored on non-ARM hosts")) return EXIT_FAILURE;
    if (!Check(x86.recommended_worker_limit == 4U, "worker limit remains bounded on high-core hosts")) return EXIT_FAILURE;

    const auto single_core = BuildHostCpuInfo({HostArchitecture::Arm64, 0U, 0U, true});
    if (!Check(single_core.online_logical_cpu_count == 1U,
               "invalid CPU counts fall back to one logical CPU")) return EXIT_FAILURE;
    if (!Check(single_core.recommended_worker_limit == 1U,
               "worker limit respects a single-core host")) return EXIT_FAILURE;

    const auto live_probe = aot::hardware::ProbeHostCpu();
    if (!Check(live_probe.online_logical_cpu_count >= 1U,
               "live host probe always returns a valid logical CPU count")) return EXIT_FAILURE;
    const auto live_info = aot::hardware::DetectHostCpuInfo();
    if (!Check(live_info.online_logical_cpu_count >= 1U,
               "live host profile preserves a valid logical CPU count")) return EXIT_FAILURE;

    const std::string report = aot::hardware::FormatHostCpuInfoReport(arm64);
    if (!Check(report.find("ARM64 / AArch64") != std::string::npos,
               "report names the detected process architecture")) return EXIT_FAILURE;
    if (!Check(report.find("CPU affinity: not forced") != std::string::npos,
               "report documents that CPU affinity is not pinned")) return EXIT_FAILURE;
    if (!Check(report.find("SoC model matching: not used") != std::string::npos,
               "report documents capability-based detection")) return EXIT_FAILURE;

    std::cout << "Host CPU tests passed: ABI, HWCAP, conservative fallback, worker cap, and report.\n";
    return EXIT_SUCCESS;
}
