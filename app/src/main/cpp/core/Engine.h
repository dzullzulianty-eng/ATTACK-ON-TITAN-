#pragma once

#include <string_view>

namespace aot::engine {

/** Identifies this first-stage native engine foundation. */
[[nodiscard]] std::string_view GetEngineInfo() noexcept;

/** Explicitly reports what is and is not implemented in Stage 1. */
[[nodiscard]] std::string_view GetEngineStatus() noexcept;

}  // namespace aot::engine
