#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"
#ifndef __EMSCRIPTEN__
#include "imgui_impl_opengl3.h"
#endif
#include "imgui_bridge.h"

extern "C" {

bool ImGui_Bridge_InitForSDLRenderer(SDL_Window *w, SDL_Renderer *r) {
    if (!ImGui_ImplSDL3_InitForSDLRenderer(w, r)) return false;
    if (!ImGui_ImplSDLRenderer3_Init(r)) return false;
    return true;
}

void ImGui_Bridge_ShutdownForSDLRenderer(void) {
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
}

void ImGui_Bridge_NewFrameForSDLRenderer(void) {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void ImGui_Bridge_RenderForSDLRenderer(SDL_Renderer *r) {
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), r);
}

#ifndef __EMSCRIPTEN__
bool ImGui_Bridge_InitForOpenGL(SDL_Window *w, SDL_GLContext ctx, const char *glsl_version) {
    if (!ImGui_ImplSDL3_InitForOpenGL(w, ctx)) return false;
    if (!ImGui_ImplOpenGL3_Init(glsl_version)) return false;
    return true;
}

void ImGui_Bridge_ShutdownForOpenGL(void) {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
}

void ImGui_Bridge_NewFrameForOpenGL(void) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void ImGui_Bridge_RenderForOpenGL(void) {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
#endif // __EMSCRIPTEN__

bool ImGui_Bridge_ProcessEvent(const SDL_Event *e) {
    return ImGui_ImplSDL3_ProcessEvent(e);
}

} // extern "C"
