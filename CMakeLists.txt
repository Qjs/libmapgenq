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
# SDL3: built from the vendored submodule (third_party/SDL). This is the
# primary SDL3 source for both native and web builds. The adapter target and
# examples below key off the SDL3::SDL3-static target this creates.
# ---------------------------------------------------------------------------
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/third_party/SDL/CMakeLists.txt)
    set(SDL_STATIC ON  CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_TEST   OFF CACHE BOOL "" FORCE)
    add_subdirectory(third_party/SDL EXCLUDE_FROM_ALL)
elseif(MAPGENQ_BUILD_EXAMPLES)
    # MAPGENQ_BUILD_EXAMPLES is defined via -D / the cache before configure, or
    # is empty/false here (option() is set below). Empty/false skips this branch,
    # which is fine: the examples block further down re-checks for SDL3.
    message(FATAL_ERROR
        "third_party/SDL is missing but MAPGENQ_BUILD_EXAMPLES=ON. "
        "Run: git submodule update --init --recursive")
endif()

if(TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static)
    add_library(mapgenq_sdl3 STATIC src/mg_sdl3.c)
    target_link_libraries(mapgenq_sdl3 PUBLIC mapgenq)
    if(TARGET SDL3::SDL3-static)
        target_link_libraries(mapgenq_sdl3 PUBLIC SDL3::SDL3-static)
    else()
        target_link_libraries(mapgenq_sdl3 PUBLIC SDL3::SDL3)
    endif()
    message(STATUS "mapgenq: building SDL3 adapter target")
else()
    message(STATUS "mapgenq: SDL3 not found, skipping mapgenq_sdl3 target")
endif()

# ---------------------------------------------------------------------------
# Optional examples: 2D + 3D OpenGL demos. Require SDL3.
# ---------------------------------------------------------------------------
option(MAPGENQ_BUILD_EXAMPLES "Build example demos (requires SDL3 and OpenGL)" OFF)

if(MAPGENQ_BUILD_EXAMPLES)
    if(NOT (TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static))
        message(FATAL_ERROR "MAPGENQ_BUILD_EXAMPLES=ON but SDL3 not found")
    endif()
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    add_subdirectory(examples)
endif()
