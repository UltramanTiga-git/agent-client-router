cmake_minimum_required(VERSION 3.10)
project(agent_router_mobile C)

set(CMAKE_C_STANDARD 99)

# ── Core static library ─────────────────────────────
set(AR_SOURCES
    src/registry.c
    src/decomposer.c
    src/matcher.c
    src/ranker.c
    src/planner.c
    src/plugin_loader.c
)

add_library(agent_router STATIC ${AR_SOURCES})
target_include_directories(agent_router PUBLIC include PRIVATE src)

# ── Shared library (optional) ────────────────────────
add_library(agent_router_shared SHARED ${AR_SOURCES})
target_include_directories(agent_router_shared PUBLIC include PRIVATE src)
set_target_properties(agent_router_shared PROPERTIES OUTPUT_NAME agent_router)

# ── Example ──────────────────────────────────────────
add_executable(example example/main.c)
target_link_libraries(example agent_router)

# ── Tests ────────────────────────────────────────────
add_executable(test_router test/test_router.c)
target_link_libraries(test_router agent_router)

enable_testing()
add_test(NAME test_router COMMAND test_router)

# ── Cross-compile notes ──────────────────────────────
#
# Android NDK:
#   cmake -DCMAKE_TOOLCHAIN_FILE=$NDK/build/cmake/android.toolchain.cmake \
#         -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-21 ..
#
# iOS:
#   cmake -G Xcode -DCMAKE_SYSTEM_NAME=iOS \
#         -DCMAKE_OSX_ARCHITECTURES=arm64 ..
