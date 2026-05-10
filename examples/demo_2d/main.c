#include <SDL3/SDL.h>
#include <mapgenq/mg.h>
#include <mapgenq/mg_sdl3.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"

#include "../common/imgui_bridge.h"
#include "../common/mg_panel.h"

#include <stdio.h>
#include <time.h>

static void compute_letterbox(int win_w, int win_h, int tex_w, int tex_h, SDL_FRect *out) {
    float wr = (float)win_w / (float)tex_w;
    float hr = (float)win_h / (float)tex_h;
    float s  = wr < hr ? wr : hr;
    out->w = tex_w * s;
    out->h = tex_h * s;
    out->x = (win_w - out->w) * 0.5f;
    out->y = (win_h - out->h) * 0.5f;
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init: %s", SDL_GetError());
        return 1;
    }

    SDL_Window *win = SDL_CreateWindow("mapgenq 2D demo", 1280, 720, SDL_WINDOW_RESIZABLE);
    if (!win) { SDL_Log("SDL_CreateWindow: %s", SDL_GetError()); return 1; }

    SDL_Renderer *ren = SDL_CreateRenderer(win, NULL);
    if (!ren) { SDL_Log("SDL_CreateRenderer: %s", SDL_GetError()); return 1; }

    igCreateContext(NULL);
    ImGuiIO *io = igGetIO_Nil();
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    igStyleColorsDark(NULL);
    if (!ImGui_Bridge_InitForSDLRenderer(win, ren)) {
        SDL_Log("ImGui_Bridge_InitForSDLRenderer failed");
        return 1;
    }

    Map map;
    mg_map_init(&map);
    map.params.seed = (u32)(time(NULL) % 1001);
    mg_map_generate(&map);

    SDL_Texture *tex = NULL;
    mg_upload_texture(&map, ren, &tex);

    MgPanelState panel = { .show_wireframe = false, .auto_regenerate = false };
    bool running = true;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_Bridge_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) running = false;
        }

        ImGui_Bridge_NewFrameForSDLRenderer();

        igBegin("Map Controls", NULL, 0);
        bool regen = mg_panel_draw_map_controls(&map, &panel);
        igEnd();

        if (regen) {
            mg_map_generate(&map);
            mg_upload_texture(&map, ren, &tex);
        }

        SDL_SetRenderDrawColor(ren, 24, 24, 28, 255);
        SDL_RenderClear(ren);

        int ww, wh;
        SDL_GetWindowSize(win, &ww, &wh);
        SDL_FRect dst;
        compute_letterbox(ww, wh, (int)map.params.raster_w, (int)map.params.raster_h, &dst);
        SDL_RenderTexture(ren, tex, NULL, &dst);

        ImGui_Bridge_RenderForSDLRenderer(ren);
        SDL_RenderPresent(ren);
    }

    if (tex) SDL_DestroyTexture(tex);
    mg_map_free(&map);
    ImGui_Bridge_ShutdownForSDLRenderer();
    igDestroyContext(NULL);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
