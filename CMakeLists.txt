cmake_minimum_required(VERSION 3.22)
project(mapgenq C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------------------------------------------------------
# Core library: pure C, links only libm.
# ---------------------------------------------------------------------------
add_library(mapgenq STATIC
    src/mg_map.c
    src/mg_points.c
    src/mg_mesh.c
    src/mg_island.c
    src/mg_elevation.c
    src/mg_rivers.c
    src/mg_raster.c
    src/mg_heightmap.c
    src/mg_stb_impl.c
    third_party/delaunator-c/delaunator.c
)

target_include_directories(mapgenq
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/mapgenq
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/delaunator-c
            ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

target_link_libraries(mapgenq PUBLIC m)

option(MAPGENQ_BUILD_TESTS "Build smoke tests" OFF)

if(MAPGENQ_BUILD_TESTS)
    add_executable(mg_smoke_test tests/mg_smoke_test.c)
    target_link_libraries(mg_smoke_test PRIVATE mapgenq)
endif()

# ---------------------------------------------------------------------------
# SDL3-dependent targets. The core mapgenq library above needs no SDL; SDL3 is
# only built (from the vendored third_party/SDL submodule) when the adapter or
# the examples are requested, so a bare core build stays fast.
# ---------------------------------------------------------------------------
option(MAPGENQ_BUILD_SDL3 "Build the SDL3 adapter target (compiles vendored SDL3)" OFF)
option(MAPGENQ_BUILD_EXAMPLES "Build example demos (requires SDL3 and OpenGL)" OFF)

if(MAPGENQ_BUILD_SDL3 OR MAPGENQ_BUILD_EXAMPLES)
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt)
        message(FATAL_ERROR
            "third_party/SDL is missing but an SDL3-dependent target was requested. "
            "Run: git submodule update --init --recursive")
    endif()
    set(SDL_STATIC ON  CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_TEST   OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/SDL EXCLUDE_FROM_ALL)

    add_library(mapgenq_sdl3 STATIC src/mg_sdl3.c)
    target_link_libraries(mapgenq_sdl3 PUBLIC mapgenq)
    if(TARGET SDL3::SDL3-static)
        target_link_libraries(mapgenq_sdl3 PUBLIC SDL3::SDL3-static)
    else()
        target_link_libraries(mapgenq_sdl3 PUBLIC SDL3::SDL3)
    endif()
    message(STATUS "mapgenq: building SDL3 adapter target")
endif()

# ---------------------------------------------------------------------------
# Optional examples: 2D + 3D OpenGL demos. Require SDL3 (built above).
# ---------------------------------------------------------------------------

if(MAPGENQ_BUILD_EXAMPLES)
    if(NOT (TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static))
        message(FATAL_ERROR "MAPGENQ_BUILD_EXAMPLES=ON but SDL3 not found")
    endif()
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    add_subdirectory(examples)
endif()
