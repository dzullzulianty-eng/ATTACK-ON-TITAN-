#include "GameLoader.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>

namespace aot::loader {
namespace {

constexpr std::uint32_t kSfoMagic = 0x46535000U;  // Bytes: 00 50 53 46 (\0PSF)
constexpr std::uint32_t kSfoVersion = 0x00000101U;
constexpr std::size_t kSfoHeaderSize = 20;
constexpr std::size_t kSfoIndexEntrySize = 16;
constexpr std::size_t kMaxSfoSize = 1024U * 1024U;
constexpr std::uint32_t kMaxSfoEntries = 512;
constexpr std::uint16_t kSfoUtf8String = 0x0204;
constexpr std::uint16_t kSfoUInt32 = 0x0404;

struct SupportedTitle {
    std::string_view id;
    std::string_view region;
};

constexpr std::array<SupportedTitle, 5> kSupportedTitles{{
    {"PCSB00898", "Europe / Australia"},
    {"PCSE00812", "North America"},
    {"PCSG00762", "Japan"},
    {"PCSH00253", "Asia"},
    {"PCSH00257", "Korea"},
}};

[[nodiscard]] bool ContainsRange(std::size_t total, std::size_t offset, std::size_t length) noexcept {
    return offset <= total && length <= total - offset;
}

[[nodiscard]] std::uint16_t ReadU16(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    return static_cast<std::uint16_t>(bytes[offset]) |
           static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[offset + 1]) << 8U);
}

[[nodiscard]] std::uint32_t ReadU32(std::span<const std::uint8_t> bytes, std::size_t offset) noexcept {
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}

[[nodiscard]] std::optional<std::string> ReadSfoString(
    std::span<const std::uint8_t> bytes,
    std::size_t key_table_start,
    std::size_t key_table_end,
    std::size_t data_table_start,
    std::uint16_t key_offset,
    std::uint16_t format,
    std::uint32_t data_length,
    std::uint32_t data_offset) {
    if (format != kSfoUtf8String || data_length == 0) {
        return std::nullopt;
    }

    if (!ContainsRange(key_table_end, key_table_start + key_offset, 1)) {
        return std::nullopt;
    }

    const std::size_t key_start = key_table_start + key_offset;
    if (key_start >= key_table_end) {
        return std::nullopt;
    }

    auto key_end = key_start;
    while (key_end < key_table_end && bytes[key_end] != 0) {
        ++key_end;
    }
    if (key_end == key_table_end) {
        return std::nullopt;
    }

    if (data_offset > std::numeric_limits<std::size_t>::max() - data_table_start) {
        return std::nullopt;
    }
    const std::size_t value_start = data_table_start + data_offset;
    if (!ContainsRange(bytes.size(), value_start, data_length)) {
        return std::nullopt;
    }

    const std::size_t value_end = value_start + data_length;
    auto terminator = value_start;
    while (terminator < value_end && bytes[terminator] != 0) {
        ++terminator;
    }
    if (terminator == value_end) {
        return std::nullopt;
    }

    std::string key(reinterpret_cast<const char*>(bytes.data() + key_start), key_end - key_start);
    std::string value(reinterpret_cast<const char*>(bytes.data() + value_start), terminator - value_start);
    if (key.empty()) {
        return std::nullopt;
    }
    return key + '\0' + value;
}

struct ParsedSfo {
    std::unordered_map<std::string, std::string> strings;
};

[[nodiscard]] std::optional<ParsedSfo> ParseSfo(
    std::span<const std::uint8_t> bytes,
    InspectionError& error) {
    if (bytes.size() < kSfoHeaderSize) {
        error = InspectionError::SfoTooSmall;
        return std::nullopt;
    }
    if (bytes.size() > kMaxSfoSize || ReadU32(bytes, 0) != kSfoMagic) {
        error = InspectionError::InvalidSfoMagic;
        return std::nullopt;
    }
    if (ReadU32(bytes, 4) != kSfoVersion) {
        error = InspectionError::UnsupportedSfoVersion;
        return std::nullopt;
    }

    const std::uint32_t key_table_raw = ReadU32(bytes, 8);
    const std::uint32_t data_table_raw = ReadU32(bytes, 12);
    const std::uint32_t entry_count = ReadU32(bytes, 16);
    if (entry_count == 0 || entry_count > kMaxSfoEntries) {
        error = InspectionError::InvalidSfoLayout;
        return std::nullopt;
    }

    const std::size_t index_size = static_cast<std::size_t>(entry_count) * kSfoIndexEntrySize;
    if (!ContainsRange(bytes.size(), kSfoHeaderSize, index_size)) {
        error = InspectionError::InvalidSfoLayout;
        return std::nullopt;
    }

    const std::size_t index_end = kSfoHeaderSize + index_size;
    const std::size_t key_table_start = key_table_raw;
    const std::size_t data_table_start = data_table_raw;
    if (key_table_start < index_end || key_table_start >= data_table_start || data_table_start > bytes.size()) {
        error = InspectionError::InvalidSfoLayout;
        return std::nullopt;
    }

    ParsedSfo parsed;
    for (std::uint32_t i = 0; i < entry_count; ++i) {
        const std::size_t entry = kSfoHeaderSize + static_cast<std::size_t>(i) * kSfoIndexEntrySize;
        const std::uint16_t key_offset = ReadU16(bytes, entry);
        const std::uint16_t format = ReadU16(bytes, entry + 2);
        const std::uint32_t data_length = ReadU32(bytes, entry + 4);
        const std::uint32_t max_length = ReadU32(bytes, entry + 8);
        const std::uint32_t data_offset = ReadU32(bytes, entry + 12);

        if (data_length > max_length || max_length > kMaxSfoSize) {
            error = InspectionError::InvalidSfoEntry;
            return std::nullopt;
        }

        if (format == kSfoUInt32) {
            if (data_offset > std::numeric_limits<std::size_t>::max() - data_table_start) {
                error = InspectionError::InvalidSfoEntry;
                return std::nullopt;
            }
            const std::size_t integer_start = data_table_start + data_offset;
            if (data_length != 4 || !ContainsRange(bytes.size(), integer_start, 4)) {
                error = InspectionError::InvalidSfoEntry;
                return std::nullopt;
            }
            continue;
        }
        if (format != kSfoUtf8String) {
            // Unknown SFO value formats are ignored unless they are required fields.
            continue;
        }

        const auto key_value = ReadSfoString(
            bytes, key_table_start, data_table_start, data_table_start,
            key_offset, format, data_length, data_offset);
        if (!key_value.has_value()) {
            error = InspectionError::InvalidSfoEntry;
            return std::nullopt;
        }

        const auto separator = key_value->find('\0');
        const std::string key = key_value->substr(0, separator);
        const std::string value = key_value->substr(separator + 1);
        if (key == "TITLE" || key == "TITLE_ID" || key == "APP_VER" || key == "CATEGORY") {
            if (!parsed.strings.emplace(key, value).second) {
                error = InspectionError::InvalidSfoEntry;
                return std::nullopt;
            }
        }
    }

    error = InspectionError::None;
    return parsed;
}

[[nodiscard]] const SupportedTitle* FindSupportedTitle(std::string_view title_id) noexcept {
    const auto it = std::find_if(kSupportedTitles.begin(), kSupportedTitles.end(),
                                 [title_id](const SupportedTitle& entry) { return entry.id == title_id; });
    return it == kSupportedTitles.end() ? nullptr : &*it;
}

[[nodiscard]] InspectionResult Failure(InspectionError error, std::string message) {
    InspectionResult result;
    result.error = error;
    result.message = std::move(message);
    return result;
}

}  // namespace

InspectionResult InspectGameFiles(
    std::span<const std::uint8_t> param_sfo,
    std::span<const std::uint8_t> eboot_header) {
    InspectionError parse_error = InspectionError::None;
    const auto parsed = ParseSfo(param_sfo, parse_error);
    if (!parsed.has_value()) {
        return Failure(parse_error, std::string(GetInspectionErrorName(parse_error)));
    }

    const auto id_it = parsed->strings.find("TITLE_ID");
    if (id_it == parsed->strings.end() || id_it->second.empty()) {
        return Failure(InspectionError::MissingTitleId, "PARAM.SFO does not contain TITLE_ID.");
    }

    const auto* supported = FindSupportedTitle(id_it->second);
    if (supported == nullptr) {
        return Failure(InspectionError::UnsupportedTitleId,
                       "The Title ID is not in the A.O.T. Wings of Freedom allowlist: " + id_it->second);
    }

    GameMetadata metadata;
    metadata.title_id = id_it->second;
    metadata.region = std::string(supported->region);
    if (const auto it = parsed->strings.find("TITLE"); it != parsed->strings.end()) {
        metadata.title = it->second;
    }
    if (const auto it = parsed->strings.find("APP_VER"); it != parsed->strings.end()) {
        metadata.app_version = it->second;
    }
    if (const auto it = parsed->strings.find("CATEGORY"); it != parsed->strings.end()) {
        metadata.category = it->second;
    }

    if (eboot_header.size() >= 0x20 &&
        eboot_header[0] == 0x53 && eboot_header[1] == 0x43 &&
        eboot_header[2] == 0x45 && eboot_header[3] == 0x00 &&
        ReadU32(eboot_header, 4) == 3U && ReadU16(eboot_header, 0x0A) == 1U) {
        // Vita SELF headers use version 3 and header type 1 (SELF).
        // This is structural recognition only, not signature verification.
        metadata.executable_kind = ExecutableKind::VitaSelf;
    } else if (eboot_header.size() >= 20 &&
               eboot_header[0] == 0x7F && eboot_header[1] == 'E' &&
               eboot_header[2] == 'L' && eboot_header[3] == 'F' &&
               eboot_header[4] == 1 && eboot_header[5] == 1 &&
               eboot_header[18] == 40 && eboot_header[19] == 0) {
        metadata.executable_kind = ExecutableKind::ArmElf32;
    } else {
        return Failure(InspectionError::InvalidExecutableHeader,
                       "eboot.bin does not contain a recognized Vita SELF or little-endian ARM ELF32 header.");
    }

    InspectionResult result;
    result.metadata = std::move(metadata);
    result.message = "Game metadata and executable header magic validated. No signature authentication or execution is performed.";
    return result;
}

std::string FormatInspectionReport(const InspectionResult& result) {
    if (!result.IsValid()) {
        return "GAME INSPECTION FAILED\n" + result.message;
    }

    std::string report = "AOT GAME CONTENT VALIDATED\n";
    report += "TITLE: " + (result.metadata.title.empty() ? std::string("(not present)") : result.metadata.title) + "\n";
    report += "TITLE_ID: " + result.metadata.title_id + "\n";
    report += "REGION: " + result.metadata.region + "\n";
    report += "APP_VER: " + (result.metadata.app_version.empty() ? std::string("(not present)") : result.metadata.app_version) + "\n";
    report += "EXECUTABLE: ";
    report += GetExecutableKindName(result.metadata.executable_kind);
    report += "\nSTATUS: Metadata and header checks passed. This does not mean the game can boot.";
    return report;
}

std::string_view GetExecutableKindName(ExecutableKind kind) noexcept {
    switch (kind) {
        case ExecutableKind::VitaSelf: return "PS Vita SELF container (SCE\\0)";
        case ExecutableKind::ArmElf32: return "ARM little-endian ELF32";
        case ExecutableKind::Unknown: return "Unknown";
    }
    return "Unknown";
}

std::string_view GetInspectionErrorName(InspectionError error) noexcept {
    switch (error) {
        case InspectionError::None: return "None";
        case InspectionError::SfoTooSmall: return "PARAM.SFO is too small.";
        case InspectionError::InvalidSfoMagic: return "Invalid PARAM.SFO magic or file size.";
        case InspectionError::UnsupportedSfoVersion: return "Unsupported PARAM.SFO version.";
        case InspectionError::InvalidSfoLayout: return "PARAM.SFO table offsets or entry count are invalid.";
        case InspectionError::InvalidSfoEntry: return "A PARAM.SFO entry has invalid offsets, lengths, or encoding.";
        case InspectionError::MissingTitleId: return "PARAM.SFO is missing the required TITLE_ID.";
        case InspectionError::UnsupportedTitleId: return "This Title ID is not supported by the AOT-only loader.";
        case InspectionError::InvalidExecutableHeader: return "eboot.bin header is not a recognized Vita SELF or ARM ELF32 file.";
    }
    return "Unknown inspection error.";
}

}  // namespace aot::loader
