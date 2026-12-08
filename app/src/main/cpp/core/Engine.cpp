#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 3D";
}

std::string_view GetEngineStatus() noexcept {
    return "Host CPU topology is probed from documented Android/Linux sysfs attributes when readable. Capacity grouping is advisory and does not identify an exact Helio SKU or pin threads. The ARMv7-A A32 interpreter remains an instruction subset; runtime frame pacing, rendering, texture cache, background workers, Thumb-2, guest memory, Vita kernel, GPU, and game execution are not implemented or connected yet.";
}

}  // namespace aot::engine
