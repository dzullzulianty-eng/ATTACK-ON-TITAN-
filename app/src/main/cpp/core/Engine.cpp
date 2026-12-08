#include "Engine.h"

namespace aot::engine {

std::string_view GetEngineInfo() noexcept {
    return "AOT Freedom Native Engine | C++20 | Stage 4A";
}

std::string_view GetEngineStatus() noexcept {
    return "The Android app can retain one user-selected extracted A.O.T. game folder through a persistable Storage Access Framework read grant, re-inspect it on foreground start, retry inspection, remove the saved selection, and share a test report. The native loader validates bounded PARAM.SFO metadata and an eboot.bin header only. It does not authenticate, decrypt, load, or execute the game; the ARMv7-A A32 interpreter remains an instruction subset and the Vita memory system, kernel, renderer, GPU, audio, and actual game execution are not implemented or connected yet.";
}

}  // namespace aot::engine
