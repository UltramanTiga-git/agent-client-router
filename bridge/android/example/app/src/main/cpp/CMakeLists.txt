cmake_minimum_required(VERSION 3.10)
project(agent_router_jni C)

set(CMAKE_C_STANDARD 99)

# Paths relative to this file — adjust if you move files around.
# Assumes you copied include/ and src/ into the cpp/ directory.
set(AR_ROOT ${CMAKE_CURRENT_SOURCE_DIR})

add_library(agent_router SHARED
    # Core library
    ${AR_ROOT}/src/registry.c
    ${AR_ROOT}/src/decomposer.c
    ${AR_ROOT}/src/matcher.c
    ${AR_ROOT}/src/ranker.c
    ${AR_ROOT}/src/planner.c
    ${AR_ROOT}/src/plugin_loader.c
    # JNI bridge
    ${AR_ROOT}/jni_bridge.c
)

target_include_directories(agent_router PRIVATE
    ${AR_ROOT}/include
    ${AR_ROOT}/src
)

# Strip in release for smaller .so
target_link_libraries(agent_router log)
