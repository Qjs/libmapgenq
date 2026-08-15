#include <SDL3/SDL.h>
#include <mapgenq/mg.h>
#include <mapgenq/mg_sdl3.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"

#include "../common/imgui_bridge.h"
#include "../common/mg_panel.h"

#include <stdio.h>
#include <time.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

typedef struct {
    SDL_Window   *win;
    SDL_Renderer *ren;
    Map           map;
    SDL_Texture  *tex;
    MgPanelState  panel;
    bool          running;
} DemoCtx;

#ifdef __EMSCRIPTEN__
// Keep the SDL window (and its WebGL canvas) sized to the browser viewport so
// the demo renders full-window and crisp instead of in a fixed letterboxed box.
static EM_BOOL on_browser_resize(int type, const EmscriptenUiEvent *ev, void *arg) {
    (void)type; (void)ev;
    DemoCtx *ctx = (DemoCtx *)arg;
    int w = (int)EM_ASM_INT({ return window.innerWidth; });
    int h = (int)EM_ASM_INT({ return window.innerHeight; });
    // SDL3's Emscripten backend resizes the canvas drawable itself; only drive
    // the SDL window size here so the two stay in sync.
    SDL_SetWindowSize(ctx->win, w, h);
    return EM_TRUE;
}
#endif

static void compute_letterbox(int win_w, int win_h, int tex_w, int tex_h, SDL_FRect *out) {
    float wr = (float)win_w / (float)tex_w;
    float hr = (float)win_h / (float)tex_h;
    float s  = wr < hr ? wr : hr;
    out->w = tex_w * s;
    out->h = tex_h * s;
    out->x = (win_w - out->w) * 0.5f;
    out->y = (win_h - out->h) * 0.5f;
}

static void frame(void *arg) {
    DemoCtx *ctx = (DemoCtx *)arg;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        ImGui_Bridge_ProcessEvent(&ev);
        if (ev.type == SDL_EVENT_QUIT) ctx->running = false;
        if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) ctx->running = false;
    }

    ImGui_Bridge_NewFrameForSDLRenderer();

    igBegin("Map Controls", NULL, 0);
    bool regen = mg_panel_draw_map_controls(&ctx->map, &ctx->panel);
    igEnd();

    if (regen) {
        mg_map_generate(&ctx->map);
        mg_upload_texture(&ctx->map, ctx->ren, &ctx->tex);
    }

    SDL_SetRenderDrawColor(ctx->ren, 24, 24, 28, 255);
    SDL_RenderClear(ctx->ren);

    int ww, wh;
    SDL_GetWindowSize(ctx->win, &ww, &wh);
    SDL_FRect dst;
    compute_letterbox(ww, wh, (int)ctx->map.params.raster_w, (int)ctx->map.params.raster_h, &dst);
    SDL_RenderTexture(ctx->ren, ctx->tex, NULL, &dst);

    ImGui_Bridge_RenderForSDLRenderer(ctx->ren);
    SDL_RenderPresent(ctx->ren);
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

    DemoCtx ctx = {
        .win = win,
        .ren = ren,
        .tex = NULL,
        .panel = (MgPanelState){ .show_wireframe = false, .auto_regenerate = false },
        .running = true,
    };
    mg_map_init(&ctx.map);
    ctx.map.params.seed = (u32)(time(NULL) % 1001);
    mg_map_generate(&ctx.map);
    mg_upload_texture(&ctx.map, ren, &ctx.tex);

#ifdef __EMSCRIPTEN__
    // TEMP diagnostic: resize disabled
    emscripten_set_main_loop_arg(frame, &ctx, 0, true);
#else
    while (ctx.running) frame(&ctx);
#endif

    if (ctx.tex) SDL_DestroyTexture(ctx.tex);
    mg_map_free(&ctx.map);
    ImGui_Bridge_ShutdownForSDLRenderer();
    igDestroyContext(NULL);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
