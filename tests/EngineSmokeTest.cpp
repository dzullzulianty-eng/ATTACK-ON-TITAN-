#include "Engine.h"

#include <cstdlib>
#include <iostream>
#include <string_view>

int main() {
    const auto info = aot::engine::GetEngineInfo();
    const auto status = aot::engine::GetEngineStatus();

    if (info.empty() || status.empty()) {
        std::cerr << "Engine metadata must not be empty.\n";
        return EXIT_FAILURE;
    }

    if (info.find("C++20") == std::string_view::npos) {
        std::cerr << "Engine metadata does not identify the C++ standard.\n";
        return EXIT_FAILURE;
    }

    if (status.find("not implemented yet") == std::string_view::npos) {
        std::cerr << "CPU and game execution must remain clearly marked as not implemented.\n";
        return EXIT_FAILURE;
    }

    if (info.find("Stage 3B") == std::string_view::npos) {
        std::cerr << "Engine metadata does not identify Stage 3B.\n";
        return EXIT_FAILURE;
    }

    if (status.find("Thumb-2") == std::string_view::npos) {
        std::cerr << "Engine status must disclose that Thumb-2 is not implemented.\n";
        return EXIT_FAILURE;
    }

    std::cout << info << '\n' << status << '\n';
    return EXIT_SUCCESS;
}
