#pragma once

#include <array>
#include <cstdint>

namespace aot::cpu {

inline constexpr std::uint32_t kCpsrFlagN = 1U << 31U;
inline constexpr std::uint32_t kCpsrFlagZ = 1U << 30U;
inline constexpr std::uint32_t kCpsrFlagC = 1U << 29U;
inline constexpr std::uint32_t kCpsrFlagV = 1U << 28U;
inline constexpr std::uint32_t kCpsrFlagT = 1U << 5U;
inline constexpr std::uint32_t kCpsrModeMask = 0x1FU;
inline constexpr std::uint32_t kCpsrModeUser = 0x10U;

/** Architectural register snapshot for the initial A32 user-mode interpreter. */
struct CpuState final {
    // R15 stores the next instruction-fetch address, not the pipelined operand PC.
    std::array<std::uint32_t, 16> registers{};
    std::uint32_t cpsr{kCpsrModeUser};

    void Reset(std::uint32_t entry_address = 0U) noexcept;
    [[nodiscard]] bool IsThumbState() const noexcept;
    [[nodiscard]] bool GetFlag(std::uint32_t flag_mask) const noexcept;
};

/**
 * Minimal instruction-fetch interface. Read32 must return the little-endian
 * aligned instruction word or false for an unmapped/inaccessible address.
 * Guest data loads/stores are deliberately not implemented in this milestone.
 */
class InstructionMemory {
public:
    virtual ~InstructionMemory() = default;
    [[nodiscard]] virtual bool Read32(
        std::uint32_t address,
        std::uint32_t& value) const noexcept = 0;
};

enum class StepStatus : std::uint8_t {
    Executed,
    ConditionFailed,
    MemoryFault,
    MisalignedProgramCounter,
    ThumbStateNotSupported,
    UnsupportedInstruction,
};

struct StepResult final {
    StepStatus status{StepStatus::UnsupportedInstruction};
    std::uint32_t instruction_address{0U};
    std::uint32_t instruction{0U};
};

/** Executes the currently supported ARMv7-A A32 instruction subset. */
class ArmV7Interpreter final {
public:
    [[nodiscard]] static StepResult StepA32(
        CpuState& state,
        const InstructionMemory& memory) noexcept;
};

[[nodiscard]] const char* GetStepStatusName(StepStatus status) noexcept;

}  // namespace aot::cpu
