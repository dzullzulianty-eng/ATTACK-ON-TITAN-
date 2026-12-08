#pragma once

#include <string_view>

namespace aot::engine {

/** Identifies the current native engine milestone. */
[[nodiscard]] std::string_view GetEngineInfo() noexcept;

/** Explicitly reports what is and is not implemented in the current stage. */
[[nodiscard]] std::string_view GetEngineStatus() noexcept;

}  // namespace aot::engine
