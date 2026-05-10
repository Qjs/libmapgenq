#ifndef MAPGENQ_DEMO_IMGUI_BRIDGE_H
#define MAPGENQ_DEMO_IMGUI_BRIDGE_H

#include <SDL3/SDL.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// SDL_Renderer backend (used by the 2D demo).
bool ImGui_Bridge_InitForSDLRenderer(SDL_Window *w, SDL_Renderer *r);
void ImGui_Bridge_ShutdownForSDLRenderer(void);
void ImGui_Bridge_NewFrameForSDLRenderer(void);
void ImGui_Bridge_RenderForSDLRenderer(SDL_Renderer *r);

// OpenGL backend (used by the 3D demo). glsl_version e.g. "#version 330 core".
bool ImGui_Bridge_InitForOpenGL(SDL_Window *w, SDL_GLContext ctx, const char *glsl_version);
void ImGui_Bridge_ShutdownForOpenGL(void);
void ImGui_Bridge_NewFrameForOpenGL(void);
void ImGui_Bridge_RenderForOpenGL(void);

// Common to both backends.
bool ImGui_Bridge_ProcessEvent(const SDL_Event *e);

#ifdef __cplusplus
}
#endif

#endif
