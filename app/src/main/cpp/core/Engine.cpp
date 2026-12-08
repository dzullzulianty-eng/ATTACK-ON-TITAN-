#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 2";
}

std::string_view GetEngineStatus() noexcept {
    return "Game metadata inspection is available. PS Vita CPU/GPU emulation and game execution are not implemented yet.";
}

}  // namespace aot::engine
