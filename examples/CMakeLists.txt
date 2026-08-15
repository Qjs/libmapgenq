# Built only when MAPGENQ_BUILD_EXAMPLES=ON. The parent CMakeLists.txt
# guarantees SDL3 is available before adding this subdirectory.

set(CIMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/cimgui)
set(IMGUI_DIR  ${CIMGUI_DIR}/imgui)

# cimgui_demo: cimgui core + imgui core + SDL3 / SDLRenderer3 / OpenGL3 backends.
add_library(cimgui_demo STATIC
    ${CIMGUI_DIR}/cimgui.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdl3.cpp
    ${IMGUI_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)

# OpenGL3 ImGui backend is only used by the 3D demo, which is native-only.
if(NOT EMSCRIPTEN)
    target_sources(cimgui_demo PRIVATE
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
    )
endif()

target_include_directories(cimgui_demo PUBLIC
    ${CIMGUI_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_compile_definitions(cimgui_demo PUBLIC
    IMGUI_DISABLE_OBSOLETE_FUNCTIONS=1
)

if(TARGET SDL3::SDL3-static)
    target_link_libraries(cimgui_demo PUBLIC SDL3::SDL3-static)
else()
    target_link_libraries(cimgui_demo PUBLIC SDL3::SDL3)
endif()

# 2D demo: SDL_Renderer + cimgui (SDLRenderer3 backend).
add_executable(mapgenq_demo_2d
    demo_2d/main.c
    common/mg_panel.c
    common/imgui_bridge.cpp
)
target_include_directories(mapgenq_demo_2d PRIVATE common)
target_link_libraries(mapgenq_demo_2d PRIVATE
    mapgenq
    mapgenq_sdl3
    cimgui_demo
)
if(TARGET SDL3::SDL3-static)
    target_link_libraries(mapgenq_demo_2d PRIVATE SDL3::SDL3-static)
else()
    target_link_libraries(mapgenq_demo_2d PRIVATE SDL3::SDL3)
endif()

if(EMSCRIPTEN)
    set(DEMO2D_SHELL ${CMAKE_CURRENT_SOURCE_DIR}/demo_2d/shell.html)
    set_target_properties(mapgenq_demo_2d PROPERTIES
        SUFFIX ".html"
        LINK_DEPENDS ${DEMO2D_SHELL}
    )
    target_link_options(mapgenq_demo_2d PRIVATE
        "-sALLOW_MEMORY_GROWTH=1"
        "-sSTACK_SIZE=4MB"
        "--shell-file=${DEMO2D_SHELL}"
    )
endif()

if(NOT EMSCRIPTEN)

# Shader embedding for the 3D demo.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake)

set(SHADER_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/demo_3d_gen)
file(MAKE_DIRECTORY ${SHADER_GEN_DIR})

set(VERT_SRC ${CMAKE_CURRENT_SOURCE_DIR}/demo_3d/shaders/terrain.vert)
set(FRAG_SRC ${CMAKE_CURRENT_SOURCE_DIR}/demo_3d/shaders/terrain.frag)
set(SHADERS_H ${SHADER_GEN_DIR}/shaders.h)

add_custom_command(
    OUTPUT ${SHADERS_H}
    COMMAND ${CMAKE_COMMAND}
        -DEMBED_VERT_SRC=${VERT_SRC}
        -DEMBED_FRAG_SRC=${FRAG_SRC}
        -DEMBED_OUT=${SHADERS_H}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shaders_run.cmake
    DEPENDS ${VERT_SRC} ${FRAG_SRC}
            ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shader.cmake
            ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shaders_run.cmake
    COMMENT "Embedding terrain shaders into shaders.h"
    VERBATIM
)
add_custom_target(demo_3d_shaders DEPENDS ${SHADERS_H})

# 3D demo: SDL3 + OpenGL 3.3 core + cimgui (OpenGL3 backend).
find_package(OpenGL REQUIRED)

add_executable(mapgenq_demo_3d
    demo_3d/main.c
    demo_3d/camera.c
    demo_3d/terrain.c
    common/mg_panel.c
    common/imgui_bridge.cpp
)
add_dependencies(mapgenq_demo_3d demo_3d_shaders)
target_include_directories(mapgenq_demo_3d PRIVATE
    common
    demo_3d
    ${SHADER_GEN_DIR}
)
target_link_libraries(mapgenq_demo_3d PRIVATE
    mapgenq
    cimgui_demo
    OpenGL::GL
)
if(TARGET SDL3::SDL3-static)
    target_link_libraries(mapgenq_demo_3d PRIVATE SDL3::SDL3-static)
else()
    target_link_libraries(mapgenq_demo_3d PRIVATE SDL3::SDL3)
endif()

endif() # NOT EMSCRIPTEN (3D demo)
