#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 3C";
}

std::string_view GetEngineStatus() noexcept {
    return "Adaptive device performance profiles are available for Android ARM64 hosts. The ARMv7-A A32 interpreter remains an instruction subset; runtime frame pacing, rendering, texture cache, background workers, Thumb-2, guest memory, Vita kernel, GPU, and game execution are not implemented or connected yet.";
}

}  // namespace aot::engine
