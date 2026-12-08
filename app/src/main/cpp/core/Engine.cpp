#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 3E";
}

std::string_view GetEngineStatus() noexcept {
    return "Foreground thermal monitoring updates the device profile from Android thermal-status and power-save events. Sustained Performance Mode support is reported but not enabled automatically. Thermal exposure is a system status duration, not measured CPU temperature, frequency, or FPS. The ARMv7-A A32 interpreter remains an instruction subset; runtime frame pacing, rendering, texture cache, background workers, Thumb-2, guest memory, Vita kernel, GPU, and game execution are not implemented or connected yet.";
}

}  // namespace aot::engine
