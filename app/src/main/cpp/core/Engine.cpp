#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 1";
}

std::string_view GetEngineStatus() noexcept {
    return "Foundation ready. PS Vita emulation and game execution are not implemented yet.";
}

}  // namespace aot::engine
