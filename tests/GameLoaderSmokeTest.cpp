#include "GameLoader.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

void WriteU16(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint16_t value) {
    bytes[offset] = static_cast<std::uint8_t>(value & 0xFFU);
    bytes[offset + 1] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
}

void WriteU32(std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint32_t value) {
    for (unsigned int i = 0; i < 4; ++i) {
        bytes[offset + i] = static_cast<std::uint8_t>((value >> (8U * i)) & 0xFFU);
    }
}

std::vector<std::uint8_t> BuildSfo(const std::map<std::string, std::string>& values) {
    const std::size_t index_start = 20;
    const std::size_t key_start = index_start + values.size() * 16;

    std::vector<std::uint8_t> keys;
    std::vector<std::uint8_t> data;
    struct Entry { std::uint16_t key_offset; std::uint32_t data_offset; std::uint32_t length; };
    std::vector<Entry> entries;

    for (const auto& [key, value] : values) {
        const auto key_offset = static_cast<std::uint16_t>(keys.size());
        keys.insert(keys.end(), key.begin(), key.end());
        keys.push_back(0);

        const auto data_offset = static_cast<std::uint32_t>(data.size());
        data.insert(data.end(), value.begin(), value.end());
        data.push_back(0);
        entries.push_back({key_offset, data_offset, static_cast<std::uint32_t>(value.size() + 1)});
    }

    const std::size_t unaligned_data_start = key_start + keys.size();
    const std::size_t data_start = (unaligned_data_start + 3U) & ~std::size_t(3U);
    std::vector<std::uint8_t> bytes(data_start + data.size(), 0);

    WriteU32(bytes, 0, 0x46535000U);
    WriteU32(bytes, 4, 0x00000101U);
    WriteU32(bytes, 8, static_cast<std::uint32_t>(key_start));
    WriteU32(bytes, 12, static_cast<std::uint32_t>(data_start));
    WriteU32(bytes, 16, static_cast<std::uint32_t>(entries.size()));

    std::copy(keys.begin(), keys.end(), bytes.begin() + static_cast<std::ptrdiff_t>(key_start));
    std::copy(data.begin(), data.end(), bytes.begin() + static_cast<std::ptrdiff_t>(data_start));

    std::size_t entry_index = 0;
    for (const auto& [key, value] : values) {
        (void)key;
        (void)value;
        const std::size_t offset = index_start + entry_index * 16;
        WriteU16(bytes, offset, entries[entry_index].key_offset);
        WriteU16(bytes, offset + 2, 0x0204U);
        WriteU32(bytes, offset + 4, entries[entry_index].length);
        WriteU32(bytes, offset + 8, entries[entry_index].length);
        WriteU32(bytes, offset + 12, entries[entry_index].data_offset);
        ++entry_index;
    }
    return bytes;
}

bool Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main() {
    const auto sfo = BuildSfo({
        {"APP_VER", "01.00"},
        {"CATEGORY", "gd"},
        {"TITLE", "A.O.T. Wings of Freedom"},
        {"TITLE_ID", "PCSB00898"},
    });
    std::array<std::uint8_t, 32> self_header{};
    self_header[0] = 0x53; self_header[1] = 0x43;
    self_header[2] = 0x45; self_header[3] = 0x00;
    self_header[4] = 3;
    self_header[0x0A] = 1;

    const auto valid = aot::loader::InspectGameFiles(sfo, self_header);
    if (!Check(valid.IsValid(), "valid AOT metadata and SELF header are accepted")) return EXIT_FAILURE;
    if (!Check(valid.metadata.title_id == "PCSB00898", "Title ID is read from SFO")) return EXIT_FAILURE;
    if (!Check(valid.metadata.region == "Europe / Australia", "region is mapped from Title ID")) return EXIT_FAILURE;
    if (!Check(valid.metadata.title == "A.O.T. Wings of Freedom", "title is read from SFO")) return EXIT_FAILURE;
    if (!Check(valid.metadata.executable_kind == aot::loader::ExecutableKind::VitaSelf, "SELF header is classified")) return EXIT_FAILURE;

    auto bad_magic = sfo;
    bad_magic[0] = 0x01;
    const auto invalid_magic = aot::loader::InspectGameFiles(bad_magic, self_header);
    if (!Check(invalid_magic.error == aot::loader::InspectionError::InvalidSfoMagic, "invalid SFO magic is rejected")) return EXIT_FAILURE;

    auto bad_offsets = sfo;
    WriteU32(bad_offsets, 8, 0xFFFFFFF0U);
    const auto invalid_offsets = aot::loader::InspectGameFiles(bad_offsets, self_header);
    if (!Check(invalid_offsets.error == aot::loader::InspectionError::InvalidSfoLayout, "out-of-range SFO offsets are rejected")) return EXIT_FAILURE;

    const auto unsupported_sfo = BuildSfo({{"TITLE_ID", "PCSE00000"}});
    const auto unsupported_id = aot::loader::InspectGameFiles(unsupported_sfo, self_header);
    if (!Check(unsupported_id.error == aot::loader::InspectionError::UnsupportedTitleId, "unrelated Title ID is rejected")) return EXIT_FAILURE;

    const auto no_title_id = BuildSfo({{"TITLE", "Missing ID"}});
    const auto missing_id = aot::loader::InspectGameFiles(no_title_id, self_header);
    if (!Check(missing_id.error == aot::loader::InspectionError::MissingTitleId, "missing TITLE_ID is rejected")) return EXIT_FAILURE;

    for (const auto& id : {"PCSB00898", "PCSE00812", "PCSG00762", "PCSH00253", "PCSH00257"}) {
        const auto regional_sfo = BuildSfo({{"TITLE_ID", id}});
        const auto regional_result = aot::loader::InspectGameFiles(regional_sfo, self_header);
        if (!Check(regional_result.IsValid(), "each configured AOT regional Title ID is accepted")) return EXIT_FAILURE;
    }

    const auto truncated_sfo = aot::loader::InspectGameFiles(
        std::span<const std::uint8_t>(sfo.data(), 12), self_header);
    if (!Check(truncated_sfo.error == aot::loader::InspectionError::SfoTooSmall, "truncated SFO header is rejected")) return EXIT_FAILURE;

    const auto invalid_executable = aot::loader::InspectGameFiles(sfo, std::array<std::uint8_t, 4>{0, 1, 2, 3});
    if (!Check(invalid_executable.error == aot::loader::InspectionError::InvalidExecutableHeader, "unknown eboot header is rejected")) return EXIT_FAILURE;

    const auto truncated_self = aot::loader::InspectGameFiles(
        sfo, std::array<std::uint8_t, 4>{0x53, 0x43, 0x45, 0x00});
    if (!Check(truncated_self.error == aot::loader::InspectionError::InvalidExecutableHeader,
               "truncated SELF magic without a complete fixed header is rejected")) return EXIT_FAILURE;

    auto wrong_self_version = self_header;
    wrong_self_version[4] = 2;
    const auto invalid_self_version = aot::loader::InspectGameFiles(sfo, wrong_self_version);
    if (!Check(invalid_self_version.error == aot::loader::InspectionError::InvalidExecutableHeader,
               "non-Vita SELF header version is rejected")) return EXIT_FAILURE;

    std::array<std::uint8_t, 20> elf_header{};
    elf_header[0] = 0x7F; elf_header[1] = 'E'; elf_header[2] = 'L'; elf_header[3] = 'F';
    elf_header[4] = 1; elf_header[5] = 1; elf_header[18] = 40;
    const auto elf_result = aot::loader::InspectGameFiles(sfo, elf_header);
    if (!Check(elf_result.IsValid() && elf_result.metadata.executable_kind == aot::loader::ExecutableKind::ArmElf32,
               "little-endian ARM ELF32 header is recognized")) return EXIT_FAILURE;

    const auto report = aot::loader::FormatInspectionReport(valid);
    if (!Check(report.find("does not mean the game can boot") != std::string::npos,
               "inspection report does not overclaim game boot support")) return EXIT_FAILURE;

    std::cout << "Game loader tests passed: SFO parsing, allowlist, SELF/ELF detection, malformed-input rejection.\n";
    return EXIT_SUCCESS;
}
