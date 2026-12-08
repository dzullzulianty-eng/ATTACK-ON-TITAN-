#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace aot::loader {

enum class ExecutableKind {
    VitaSelf,
    ArmElf32,
    Unknown,
};

enum class InspectionError {
    None,
    SfoTooSmall,
    InvalidSfoMagic,
    UnsupportedSfoVersion,
    InvalidSfoLayout,
    InvalidSfoEntry,
    MissingTitleId,
    UnsupportedTitleId,
    InvalidExecutableHeader,
};

struct GameMetadata {
    std::string title;
    std::string title_id;
    std::string app_version;
    std::string category;
    std::string region;
    ExecutableKind executable_kind{ExecutableKind::Unknown};
};

struct InspectionResult {
    InspectionError error{InspectionError::None};
    GameMetadata metadata;
    std::string message;

    [[nodiscard]] bool IsValid() const noexcept {
        return error == InspectionError::None;
    }
};

/**
 * Validates PARAM.SFO bytes and the beginning of eboot.bin for the supported
 * A.O.T. Wings of Freedom PS Vita releases. This is metadata inspection only:
 * it does not decrypt, load, link, or execute SELF/ELF code.
 */
[[nodiscard]] InspectionResult InspectGameFiles(
    std::span<const std::uint8_t> param_sfo,
    std::span<const std::uint8_t> eboot_header);

[[nodiscard]] std::string FormatInspectionReport(const InspectionResult& result);
[[nodiscard]] std::string_view GetExecutableKindName(ExecutableKind kind) noexcept;
[[nodiscard]] std::string_view GetInspectionErrorName(InspectionError error) noexcept;

}  // namespace aot::loader
