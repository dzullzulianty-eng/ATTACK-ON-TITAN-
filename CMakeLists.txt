cmake_minimum_required(VERSION 3.22)
project(aot_freedom_native_tests LANGUAGES CXX)

include(CTest)

set(AOT_CORE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/app/src/main/cpp")

add_library(aot_core_host STATIC
    ${AOT_CORE_DIR}/core/Engine.cpp
    ${AOT_CORE_DIR}/loader/GameLoader.cpp
    ${AOT_CORE_DIR}/hardware/HostCpuInfo.cpp
    ${AOT_CORE_DIR}/hardware/HostCpuTopology.cpp
    ${AOT_CORE_DIR}/hardware/RuntimeProfile.cpp
    ${AOT_CORE_DIR}/hardware/ThermalSession.cpp
    ${AOT_CORE_DIR}/cpu/ArmV7Cpu.cpp
)

target_include_directories(aot_core_host PUBLIC
    ${AOT_CORE_DIR}/core
    ${AOT_CORE_DIR}/loader
    ${AOT_CORE_DIR}/hardware
    ${AOT_CORE_DIR}/cpu
)
target_compile_features(aot_core_host PUBLIC cxx_std_20)
target_compile_options(aot_core_host PRIVATE -Wall -Wextra -Wpedantic)

add_executable(aot_engine_smoke_test tests/EngineSmokeTest.cpp)
target_link_libraries(aot_engine_smoke_test PRIVATE aot_core_host)

add_executable(aot_game_loader_smoke_test tests/GameLoaderSmokeTest.cpp)
target_link_libraries(aot_game_loader_smoke_test PRIVATE aot_core_host)

add_executable(aot_host_cpu_info_test tests/HostCpuInfoTest.cpp)
target_link_libraries(aot_host_cpu_info_test PRIVATE aot_core_host)

add_executable(aot_armv7_cpu_test tests/ArmV7InterpreterTest.cpp)
target_link_libraries(aot_armv7_cpu_test PRIVATE aot_core_host)

add_executable(aot_runtime_profile_test tests/RuntimeProfileTest.cpp)
target_link_libraries(aot_runtime_profile_test PRIVATE aot_core_host)

add_executable(aot_host_cpu_topology_test tests/HostCpuTopologyTest.cpp)
target_link_libraries(aot_host_cpu_topology_test PRIVATE aot_core_host)

add_executable(aot_thermal_session_test tests/ThermalSessionTest.cpp)
target_link_libraries(aot_thermal_session_test PRIVATE aot_core_host)

if(BUILD_TESTING)
    add_test(NAME aot_engine_smoke_test COMMAND aot_engine_smoke_test)
    add_test(NAME aot_game_loader_smoke_test COMMAND aot_game_loader_smoke_test)
    add_test(NAME aot_host_cpu_info_test COMMAND aot_host_cpu_info_test)
    add_test(NAME aot_armv7_cpu_test COMMAND aot_armv7_cpu_test)
    add_test(NAME aot_runtime_profile_test COMMAND aot_runtime_profile_test)
    add_test(NAME aot_host_cpu_topology_test COMMAND aot_host_cpu_topology_test)
    add_test(NAME aot_thermal_session_test COMMAND aot_thermal_session_test)
endif()
