cmake_minimum_required(VERSION 3.22)
project(aot_freedom_native_tests LANGUAGES CXX)

include(CTest)

add_executable(aot_engine_smoke_test
    app/src/main/cpp/core/Engine.cpp
    tests/EngineSmokeTest.cpp
)

target_include_directories(aot_engine_smoke_test
    PRIVATE
        app/src/main/cpp/core
)

target_compile_features(aot_engine_smoke_test PRIVATE cxx_std_20)
target_compile_options(aot_engine_smoke_test PRIVATE -Wall -Wextra -Wpedantic)

if(BUILD_TESTING)
    add_test(NAME aot_engine_smoke_test COMMAND aot_engine_smoke_test)
endif()
