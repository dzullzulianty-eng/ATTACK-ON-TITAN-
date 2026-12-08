#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 3A";
}

std::string_view GetEngineStatus() noexcept {
    return "Host CPU capability probing is available. PS Vita ARMv7-A instruction execution, dynamic recompilation, GPU emulation, and game execution are not implemented yet.";
}

}  // namespace aot::engine
