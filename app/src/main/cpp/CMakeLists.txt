cmake_minimum_required(VERSION 3.22.1)
project(aot_android_engine LANGUAGES CXX)

add_library(aot_core STATIC
    core/Engine.cpp
    loader/GameLoader.cpp
    hardware/HostCpuInfo.cpp
    hardware/HostCpuTopology.cpp
    hardware/RuntimeProfile.cpp
    hardware/ThermalSession.cpp
    cpu/ArmV7Cpu.cpp
)

target_include_directories(aot_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/loader
        ${CMAKE_CURRENT_SOURCE_DIR}/hardware
        ${CMAKE_CURRENT_SOURCE_DIR}/cpu
)

target_compile_features(aot_core PUBLIC cxx_std_20)
set_target_properties(aot_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(aot_engine SHARED
    jni/NativeBridge.cpp
)

target_include_directories(aot_engine
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/loader
        ${CMAKE_CURRENT_SOURCE_DIR}/hardware
)

target_compile_features(aot_engine PRIVATE cxx_std_20)
target_compile_options(aot_engine PRIVATE -Wall -Wextra -Wpedantic)
target_link_libraries(aot_engine PRIVATE aot_core)
