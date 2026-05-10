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
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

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
