#include <SDL3/SDL.h>
#include <mapgenq/mg.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"

#include "../common/imgui_bridge.h"
#include "../common/mg_panel.h"
#include "camera.h"
#include "terrain.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define GRID_N 257   /* 256 quads per side */

/* Mirror the few GL bits main.c needs to call directly. The full table
 * lives inside terrain.c; here we just need glClear / glClearColor /
 * glViewport / glEnable / glDepthFunc / glUseProgram /
 * glUniformMatrix4fv / glUniform1f / glUniform1i / glUniform3f. */
typedef unsigned int   GLenum;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned int   GLbitfield;
typedef float          GLfloat;
typedef unsigned char  GLboolean;
typedef unsigned int   GLuint;

#define GL_FALSE                          0
#define GL_DEPTH_TEST                     0x0B71
#define GL_LESS                           0x0201
#define GL_COLOR_BUFFER_BIT               0x00004000
#define GL_DEPTH_BUFFER_BIT               0x00000100

typedef void (*PFN_glClear)(GLbitfield);
typedef void (*PFN_glClearColor)(GLfloat, GLfloat, GLfloat, GLfloat);
typedef void (*PFN_glViewport)(GLint, GLint, GLsizei, GLsizei);
typedef void (*PFN_glEnable)(GLenum);
typedef void (*PFN_glDepthFunc)(GLenum);
typedef void (*PFN_glUseProgram)(GLuint);
typedef void (*PFN_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat*);
typedef void (*PFN_glUniform1f)(GLint, GLfloat);
typedef void (*PFN_glUniform1i)(GLint, GLint);
typedef void (*PFN_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat);

static PFN_glClear            p_glClear;
static PFN_glClearColor       p_glClearColor;
static PFN_glViewport         p_glViewport;
static PFN_glEnable           p_glEnable;
static PFN_glDepthFunc        p_glDepthFunc;
static PFN_glUseProgram       p_glUseProgram;
static PFN_glUniformMatrix4fv p_glUniformMatrix4fv;
static PFN_glUniform1f        p_glUniform1f;
static PFN_glUniform1i        p_glUniform1i;
static PFN_glUniform3f        p_glUniform3f;

static int load_main_gl(void) {
    p_glClear            = (PFN_glClear)            SDL_GL_GetProcAddress("glClear");
    p_glClearColor       = (PFN_glClearColor)       SDL_GL_GetProcAddress("glClearColor");
    p_glViewport         = (PFN_glViewport)         SDL_GL_GetProcAddress("glViewport");
    p_glEnable           = (PFN_glEnable)           SDL_GL_GetProcAddress("glEnable");
    p_glDepthFunc        = (PFN_glDepthFunc)        SDL_GL_GetProcAddress("glDepthFunc");
    p_glUseProgram       = (PFN_glUseProgram)       SDL_GL_GetProcAddress("glUseProgram");
    p_glUniformMatrix4fv = (PFN_glUniformMatrix4fv) SDL_GL_GetProcAddress("glUniformMatrix4fv");
    p_glUniform1f        = (PFN_glUniform1f)        SDL_GL_GetProcAddress("glUniform1f");
    p_glUniform1i        = (PFN_glUniform1i)        SDL_GL_GetProcAddress("glUniform1i");
    p_glUniform3f        = (PFN_glUniform3f)        SDL_GL_GetProcAddress("glUniform3f");
    return p_glClear && p_glClearColor && p_glViewport && p_glEnable && p_glDepthFunc &&
           p_glUseProgram && p_glUniformMatrix4fv && p_glUniform1f && p_glUniform1i &&
           p_glUniform3f;
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    SDL_Window *win = SDL_CreateWindow("mapgenq 3D demo", 1280, 720,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!win) { SDL_Log("SDL_CreateWindow: %s", SDL_GetError()); return 1; }

    SDL_GLContext gl = SDL_GL_CreateContext(win);
    if (!gl) { SDL_Log("SDL_GL_CreateContext: %s", SDL_GetError()); return 1; }
    SDL_GL_MakeCurrent(win, gl);
    SDL_GL_SetSwapInterval(1);

    if (!terrain_load_gl()) return 1;
    if (!load_main_gl())    return 1;

    igCreateContext(NULL);
    ImGuiIO *io = igGetIO_Nil();
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    igStyleColorsDark(NULL);
    if (!ImGui_Bridge_InitForOpenGL(win, gl, "#version 330 core")) {
        SDL_Log("ImGui_Bridge_InitForOpenGL failed");
        return 1;
    }

    Map map; mg_map_init(&map);
    map.params.seed = (u32)(time(NULL) % 1001);
    mg_map_generate(&map);

    float *heights = (float *)malloc((size_t)GRID_N * GRID_N * sizeof(float));
    if (!heights) { fprintf(stderr, "OOM\n"); return 1; }
    if (!mg_sample_heightmap(&map.graph, GRID_N, GRID_N, heights)) {
        fprintf(stderr, "heightmap sample failed\n"); return 1;
    }

    Terrain *terrain = terrain_create(GRID_N);
    if (!terrain) return 1;
    terrain_upload_heights(terrain, heights);
    terrain_upload_raster(terrain, &map);

    unsigned prog = terrain_make_program();
    if (!prog) return 1;
    TerrainUniforms u;
    terrain_lookup_uniforms(prog, &u);

    OrbitCamera cam; orbit_camera_init(&cam);
    MgPanelState panel = { .show_wireframe = false, .auto_regenerate = false };

    float height_scale = 0.30f;
    p_glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
    p_glEnable(GL_DEPTH_TEST);
    p_glDepthFunc(GL_LESS);

    bool running = true;
    bool dragging = false;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_Bridge_ProcessEvent(&ev);

            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) running = false;

            if (!io->WantCaptureMouse) {
                if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN && ev.button.button == 1)
                    dragging = true;
                if (ev.type == SDL_EVENT_MOUSE_BUTTON_UP && ev.button.button == 1)
                    dragging = false;
                if (ev.type == SDL_EVENT_MOUSE_MOTION && dragging)
                    orbit_camera_drag(&cam, ev.motion.xrel, ev.motion.yrel);
                if (ev.type == SDL_EVENT_MOUSE_WHEEL)
                    orbit_camera_zoom(&cam, ev.wheel.y);
            } else {
                dragging = false;
            }
        }

        ImGui_Bridge_NewFrameForOpenGL();

        igBegin("Map Controls", NULL, 0);
        bool regen = mg_panel_draw_map_controls(&map, &panel);
        igSliderFloat("Height Scale", &height_scale, 0.0f, 1.0f, "%.2f", 0);
        igEnd();

        if (regen) {
            mg_map_generate(&map);
            mg_sample_heightmap(&map.graph, GRID_N, GRID_N, heights);
            terrain_upload_heights(terrain, heights);
            terrain_upload_raster(terrain, &map);
        }

        int ww, wh;
        SDL_GetWindowSizeInPixels(win, &ww, &wh);
        p_glViewport(0, 0, ww, wh);
        p_glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float view[16], proj[16];
        orbit_camera_view(&cam, view);
        perspective_matrix(60.0f * 3.14159265f / 180.0f,
                           (float)ww / (float)wh, 0.05f, 50.0f, proj);

        p_glUseProgram(prog);
        p_glUniformMatrix4fv(u.u_view, 1, GL_FALSE, view);
        p_glUniformMatrix4fv(u.u_proj, 1, GL_FALSE, proj);
        p_glUniform1f(u.u_height_scale, height_scale);
        p_glUniform1i(u.u_raster, 0);
        p_glUniform3f(u.u_light_dir, -0.4f, -0.7f, -0.6f);
        p_glUniform1i(u.u_wireframe, 0);
        terrain_draw(terrain, 0);

        if (panel.show_wireframe) {
            p_glUniform1i(u.u_wireframe, 1);
            terrain_draw(terrain, 1);
        }

        ImGui_Bridge_RenderForOpenGL();
        SDL_GL_SwapWindow(win);
    }

    terrain_destroy(terrain);
    free(heights);
    mg_map_free(&map);

    ImGui_Bridge_ShutdownForOpenGL();
    igDestroyContext(NULL);
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
