#include "ArmV7Cpu.h"

#include <cstdint>

namespace aot::cpu {
namespace {

constexpr std::uint32_t kInstructionSize = 4U;
constexpr std::uint32_t kBranchClass = 0b101U;

struct ShifterResult final {
    std::uint32_t value{0U};
    bool carry_out{false};
};

struct AddResult final {
    std::uint32_t value{0U};
    bool carry_out{false};
    bool overflow{false};
};

[[nodiscard]] bool ConditionPassed(const std::uint32_t condition, const std::uint32_t cpsr) noexcept {
    const bool n = (cpsr & kCpsrFlagN) != 0U;
    const bool z = (cpsr & kCpsrFlagZ) != 0U;
    const bool c = (cpsr & kCpsrFlagC) != 0U;
    const bool v = (cpsr & kCpsrFlagV) != 0U;

    switch (condition & 0xFU) {
        case 0x0U: return z;                 // EQ
        case 0x1U: return !z;                // NE
        case 0x2U: return c;                 // CS / HS
        case 0x3U: return !c;                // CC / LO
        case 0x4U: return n;                 // MI
        case 0x5U: return !n;                // PL
        case 0x6U: return v;                 // VS
        case 0x7U: return !v;                // VC
        case 0x8U: return c && !z;           // HI
        case 0x9U: return !c || z;           // LS
        case 0xAU: return n == v;            // GE
        case 0xBU: return n != v;            // LT
        case 0xCU: return !z && (n == v);    // GT
        case 0xDU: return z || (n != v);     // LE
        case 0xEU: return true;              // AL
        case 0xFU: return false;             // Unconditional space is not implemented here.
        default: return false;
    }
}

[[nodiscard]] std::uint32_t ReadA32Register(
    const CpuState& state,
    const std::uint32_t register_index,
    const std::uint32_t instruction_address) noexcept {
    if (register_index == 15U) {
        // A32 PC reads as the current instruction address plus eight in this subset.
        return instruction_address + 8U;
    }
    return state.registers[register_index & 0xFU];
}

[[nodiscard]] AddResult AddWithCarry(
    const std::uint32_t left,
    const std::uint32_t right,
    const bool carry_in) noexcept {
    const std::uint64_t wide = static_cast<std::uint64_t>(left) +
                               static_cast<std::uint64_t>(right) +
                               (carry_in ? 1ULL : 0ULL);
    const auto result = static_cast<std::uint32_t>(wide & 0xFFFFFFFFULL);
    const bool carry_out = (wide >> 32U) != 0U;
    const bool overflow = ((~(left ^ right) & (left ^ result)) & 0x80000000U) != 0U;
    return {result, carry_out, overflow};
}

[[nodiscard]] std::uint32_t RotateRight(const std::uint32_t value, const std::uint32_t amount) noexcept {
    const std::uint32_t rotation = amount & 31U;
    if (rotation == 0U) return value;
    return (value >> rotation) | (value << (32U - rotation));
}

[[nodiscard]] ShifterResult ShiftImmediate(
    const std::uint32_t value,
    const std::uint32_t shift_type,
    const std::uint32_t encoded_amount,
    const bool carry_in) noexcept {
    const std::uint32_t amount = encoded_amount & 31U;
    switch (shift_type & 0x3U) {
        case 0U:  // LSL
            if (amount == 0U) return {value, carry_in};
            return {value << amount, ((value >> (32U - amount)) & 1U) != 0U};

        case 1U:  // LSR; encoded zero means 32 bits.
            if (amount == 0U) return {0U, (value & 0x80000000U) != 0U};
            return {value >> amount, ((value >> (amount - 1U)) & 1U) != 0U};

        case 2U:  // ASR; encoded zero means 32 bits.
            if (amount == 0U) {
                const bool sign = (value & 0x80000000U) != 0U;
                return {sign ? 0xFFFFFFFFU : 0U, sign};
            }
            {
                std::uint32_t shifted = value >> amount;
                const bool sign = (value & 0x80000000U) != 0U;
                if (sign) shifted |= (0xFFFFFFFFU << (32U - amount));
                return {shifted, ((value >> (amount - 1U)) & 1U) != 0U};
            }

        case 3U:  // ROR; encoded zero means RRX.
            if (amount == 0U) {
                const std::uint32_t result =
                    (carry_in ? 0x80000000U : 0U) | (value >> 1U);
                return {result, (value & 1U) != 0U};
            }
            {
                const std::uint32_t result = RotateRight(value, amount);
                return {result, (result & 0x80000000U) != 0U};
            }

        default:
            return {value, carry_in};
    }
}

[[nodiscard]] bool DecodeOperand2(
    const std::uint32_t instruction,
    const CpuState& state,
    const std::uint32_t instruction_address,
    ShifterResult& result) noexcept {
    const bool carry_in = (state.cpsr & kCpsrFlagC) != 0U;
    if ((instruction & (1U << 25U)) != 0U) {
        const std::uint32_t immediate = instruction & 0xFFU;
        const std::uint32_t rotate = ((instruction >> 8U) & 0xFU) * 2U;
        result.value = RotateRight(immediate, rotate);
        result.carry_out = rotate == 0U ? carry_in : ((result.value & 0x80000000U) != 0U);
        return true;
    }

    // Only immediate-shift register operands are included in this first interpreter slice.
    if ((instruction & (1U << 4U)) != 0U) return false;
    const std::uint32_t rm = instruction & 0xFU;
    const std::uint32_t shift_type = (instruction >> 5U) & 0x3U;
    const std::uint32_t shift_amount = (instruction >> 7U) & 0x1FU;
    const std::uint32_t value = ReadA32Register(state, rm, instruction_address);
    result = ShiftImmediate(value, shift_type, shift_amount, carry_in);
    return true;
}

void UpdateNz(const std::uint32_t result, std::uint32_t& cpsr) noexcept {
    cpsr &= ~(kCpsrFlagN | kCpsrFlagZ);
    if ((result & 0x80000000U) != 0U) cpsr |= kCpsrFlagN;
    if (result == 0U) cpsr |= kCpsrFlagZ;
}

void UpdateLogicalFlags(
    const std::uint32_t result,
    const bool shifter_carry,
    std::uint32_t& cpsr) noexcept {
    UpdateNz(result, cpsr);
    cpsr &= ~kCpsrFlagC;
    if (shifter_carry) cpsr |= kCpsrFlagC;
}

void UpdateArithmeticFlags(const AddResult& result, std::uint32_t& cpsr) noexcept {
    UpdateNz(result.value, cpsr);
    cpsr &= ~(kCpsrFlagC | kCpsrFlagV);
    if (result.carry_out) cpsr |= kCpsrFlagC;
    if (result.overflow) cpsr |= kCpsrFlagV;
}

[[nodiscard]] bool ExecuteDataProcessing(
    const std::uint32_t instruction,
    CpuState& state,
    const std::uint32_t instruction_address) noexcept {
    const std::uint32_t opcode = (instruction >> 21U) & 0xFU;
    const bool set_flags = (instruction & (1U << 20U)) != 0U;
    const std::uint32_t rn_index = (instruction >> 16U) & 0xFU;
    const std::uint32_t rd_index = (instruction >> 12U) & 0xFU;
    const bool test_operation = opcode >= 8U && opcode <= 11U;

    // These encodings have special PC/exception semantics and are deliberately deferred.
    if (test_operation && (!set_flags || rd_index != 0U)) return false;
    if (!test_operation && rd_index == 15U) return false;

    ShifterResult operand2{};
    if (!DecodeOperand2(instruction, state, instruction_address, operand2)) return false;

    const std::uint32_t rn = ReadA32Register(state, rn_index, instruction_address);
    const bool carry_in = (state.cpsr & kCpsrFlagC) != 0U;
    std::uint32_t result = 0U;
    bool arithmetic = false;
    AddResult arithmetic_result{};

    switch (opcode) {
        case 0U: result = rn & operand2.value; break;                       // AND
        case 1U: result = rn ^ operand2.value; break;                       // EOR
        case 2U: arithmetic = true; arithmetic_result = AddWithCarry(rn, ~operand2.value, true); break; // SUB
        case 3U: arithmetic = true; arithmetic_result = AddWithCarry(operand2.value, ~rn, true); break; // RSB
        case 4U: arithmetic = true; arithmetic_result = AddWithCarry(rn, operand2.value, false); break; // ADD
        case 5U: arithmetic = true; arithmetic_result = AddWithCarry(rn, operand2.value, carry_in); break; // ADC
        case 6U: arithmetic = true; arithmetic_result = AddWithCarry(rn, ~operand2.value, carry_in); break; // SBC
        case 7U: arithmetic = true; arithmetic_result = AddWithCarry(operand2.value, ~rn, carry_in); break; // RSC
        case 8U: result = rn & operand2.value; break;                       // TST
        case 9U: result = rn ^ operand2.value; break;                       // TEQ
        case 10U: arithmetic = true; arithmetic_result = AddWithCarry(rn, ~operand2.value, true); break; // CMP
        case 11U: arithmetic = true; arithmetic_result = AddWithCarry(rn, operand2.value, false); break; // CMN
        case 12U: result = rn | operand2.value; break;                      // ORR
        case 13U: result = operand2.value; break;                           // MOV
        case 14U: result = rn & ~operand2.value; break;                     // BIC
        case 15U: result = ~operand2.value; break;                          // MVN
        default: return false;
    }

    if (arithmetic) result = arithmetic_result.value;

    // All calculations finish before state is committed, so unsupported encodings are non-mutating.
    if (!test_operation) state.registers[rd_index] = result;
    state.registers[15] = instruction_address + kInstructionSize;

    if (set_flags || test_operation) {
        if (arithmetic) {
            UpdateArithmeticFlags(arithmetic_result, state.cpsr);
        } else {
            UpdateLogicalFlags(result, operand2.carry_out, state.cpsr);
        }
    }
    return true;
}

[[nodiscard]] StepResult Unsupported(
    const std::uint32_t address,
    const std::uint32_t instruction) noexcept {
    return {StepStatus::UnsupportedInstruction, address, instruction};
}

}  // namespace

void CpuState::Reset(const std::uint32_t entry_address) noexcept {
    registers.fill(0U);
    registers[15] = entry_address;
    cpsr = kCpsrModeUser;
}

bool CpuState::IsThumbState() const noexcept {
    return (cpsr & kCpsrFlagT) != 0U;
}

bool CpuState::GetFlag(const std::uint32_t flag_mask) const noexcept {
    return (cpsr & flag_mask) != 0U;
}

StepResult ArmV7Interpreter::StepA32(
    CpuState& state,
    const InstructionMemory& memory) noexcept {
    const std::uint32_t pc = state.registers[15];
    if (state.IsThumbState()) return {StepStatus::ThumbStateNotSupported, pc, 0U};
    if ((pc & 0x3U) != 0U) return {StepStatus::MisalignedProgramCounter, pc, 0U};

    std::uint32_t instruction = 0U;
    if (!memory.Read32(pc, instruction)) return {StepStatus::MemoryFault, pc, 0U};

    const std::uint32_t condition = instruction >> 28U;
    if (condition == 0xFU) return Unsupported(pc, instruction);
    if (!ConditionPassed(condition, state.cpsr)) {
        state.registers[15] = pc + kInstructionSize;
        return {StepStatus::ConditionFailed, pc, instruction};
    }

    if (((instruction >> 25U) & 0x7U) == kBranchClass) {
        const std::uint32_t encoded_offset = instruction & 0x00FFFFFFU;
        std::int64_t signed_offset = static_cast<std::int64_t>(encoded_offset);
        if ((encoded_offset & 0x00800000U) != 0U) signed_offset -= 0x01000000LL;
        signed_offset *= 4LL;

        const std::uint32_t target = static_cast<std::uint32_t>(
            static_cast<std::int64_t>(pc) + 8LL + signed_offset);
        if ((instruction & (1U << 24U)) != 0U) state.registers[14] = pc + 4U;
        state.registers[15] = target;
        return {StepStatus::Executed, pc, instruction};
    }

    if (((instruction >> 26U) & 0x3U) == 0U && ExecuteDataProcessing(instruction, state, pc)) {
        return {StepStatus::Executed, pc, instruction};
    }
    return Unsupported(pc, instruction);
}

const char* GetStepStatusName(const StepStatus status) noexcept {
    switch (status) {
        case StepStatus::Executed: return "Executed";
        case StepStatus::ConditionFailed: return "ConditionFailed";
        case StepStatus::MemoryFault: return "MemoryFault";
        case StepStatus::MisalignedProgramCounter: return "MisalignedProgramCounter";
        case StepStatus::ThumbStateNotSupported: return "ThumbStateNotSupported";
        case StepStatus::UnsupportedInstruction: return "UnsupportedInstruction";
        default: return "Unknown";
    }
}

}  // namespace aot::cpu
