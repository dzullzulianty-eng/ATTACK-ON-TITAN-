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

    if (info.find("C++20") == std::string_view::npos ||
        info.find("Stage 3E") == std::string_view::npos) {
        std::cerr << "Engine metadata must identify C++20 and Stage 3E.\n";
        return EXIT_FAILURE;
    }

    if (status.find("thermal monitoring") == std::string_view::npos) {
        std::cerr << "Engine status must disclose the event-driven thermal-monitoring milestone.\n";
        return EXIT_FAILURE;
    }

    if (status.find("not implemented or connected yet") == std::string_view::npos) {
        std::cerr << "Engine status must not claim unavailable runtime systems are connected.\n";
        return EXIT_FAILURE;
    }

    std::cout << info << '\n' << status << '\n';
    return EXIT_SUCCESS;
}
