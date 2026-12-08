#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 3B";
}

std::string_view GetEngineStatus() noexcept {
    return "Initial ARMv7-A A32 interpreter supports conditional execution, data-processing operations, immediate shifts, and B/BL. Thumb-2, guest data loads/stores, exceptions, system modes, VFP/NEON, full PS Vita execution, and GPU emulation are not implemented yet.";
}

}  // namespace aot::engine
