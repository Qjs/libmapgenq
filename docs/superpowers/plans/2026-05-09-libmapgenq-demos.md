# libmapgenq Demos (2D + 3D OpenGL) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add two example programs under `examples/` that demonstrate libmapgenq end-to-end: a 2D demo (SDL3 + SDL_Renderer + cimgui) that mirrors ProceduralAdventure's cartographer's-table panel, and a 3D demo (SDL3 + OpenGL 3.3 core + cimgui) that renders the map as a textured heightfield with an orbit camera.

**Architecture:** One small new library helper (`mg_sample_heightmap`) ships in the core static library. Everything else lives under `examples/`, gated by a new `MAPGENQ_BUILD_EXAMPLES` CMake option. cimgui is vendored as a git submodule under `third_party/cimgui` and built as a single static lib reused by both demos. A shared `examples/common/mg_panel.c` provides the slider panel both demos render.

**Tech Stack:** C17 for library + demos, C++17 only for cimgui. SDL3 (existing dependency). cimgui (new submodule, with nested imgui submodule). OpenGL 3.3 core profile (function pointers loaded via `SDL_GL_GetProcAddress` — no GLAD/GLEW). CMake 3.22+.

**Reference spec:** `docs/superpowers/specs/2026-05-09-libmapgenq-demos-design.md`

---

## Task 1: Add `mg_sample_heightmap` to the library

**Files:**
- Create: `include/mapgenq/mg_heightmap.h`
- Create: `src/mg_heightmap.c`
- Modify: `include/mapgenq/mg.h`
- Modify: `tests/mg_smoke_test.c`
- Modify: `CMakeLists.txt`

- [ ] **Step 1.1: Extend smoke test with a failing assertion for the new helper**

Add the following block to `tests/mg_smoke_test.c`, immediately before the `mg_map_free(&map);` line that follows the *first* generate (the one that captures `first_pixel`/`mid_pixel`/`ncenters_1`):

```c
    // mg_sample_heightmap: regular grid sampler driven by Voronoi centers.
    {
        const u32 H_W = 64, H_H = 64;
        f32 *heights = (f32 *)malloc(H_W * H_H * sizeof(f32));
        assert(heights);
        bool ok = mg_sample_heightmap(&map.graph, H_W, H_H, heights);
        assert(ok);
        u32 nonzero = 0;
        for (u32 i = 0; i < H_W * H_H; i++) {
            assert(heights[i] >= 0.0f && heights[i] <= 1.0f);
            if (heights[i] > 0.05f) nonzero++;
        }
        assert(nonzero > 0);
        // Null/zero-arg guards.
        assert(!mg_sample_heightmap(NULL, H_W, H_H, heights));
        assert(!mg_sample_heightmap(&map.graph, 0, H_H, heights));
        assert(!mg_sample_heightmap(&map.graph, H_W, H_H, NULL));
        free(heights);
    }
```

You will also need a `#include <stdlib.h>` for `malloc`/`free`. Add it near the top of the file if not already present.

- [ ] **Step 1.2: Verify the test fails to compile**

Run:

```bash
cmake -B build -DMAPGENQ_BUILD_TESTS=ON
cmake --build build -j
```

Expected: compile error in `tests/mg_smoke_test.c` — implicit declaration of `mg_sample_heightmap`. Good.

- [ ] **Step 1.3: Create the public header**

Write `include/mapgenq/mg_heightmap.h`:

```c
#ifndef MAPGENQ_MG_HEIGHTMAP_H
#define MAPGENQ_MG_HEIGHTMAP_H

#include "mg_types.h"

// Sample the Voronoi graph onto a regular grid of size w*h.
// out_heights must point to w*h floats. Heights are in [0, 1].
// Water cells contribute 0; land cells contribute their elevation
// (clamped to [0, 1]).
//
// Sampling: for each grid cell center, find the nearest Center in the
// graph (linear scan; site_count is typically <= ~16k, demo-grade) and
// copy its elevation. Returns false on null/zero-size args.
bool mg_sample_heightmap(const MapGraph *graph, u32 w, u32 h, f32 *out_heights);

#endif
```

- [ ] **Step 1.4: Implement the helper**

Write `src/mg_heightmap.c`:

```c
#include "mg_heightmap.h"
#include <math.h>

bool mg_sample_heightmap(const MapGraph *graph, u32 w, u32 h, f32 *out_heights) {
    if (!graph || !out_heights || w == 0 || h == 0) return false;
    if (graph->num_centers == 0) return false;

    const Center *centers = graph->centers;
    const u32 nc = graph->num_centers;

    for (u32 y = 0; y < h; y++) {
        // Sample at cell centers in the [0,1]^2 domain that the
        // generator uses.
        f32 sy = ((f32)y + 0.5f) / (f32)h;
        for (u32 x = 0; x < w; x++) {
            f32 sx = ((f32)x + 0.5f) / (f32)w;

            // Linear scan for the nearest Center.
            f32 best_d2 = 1e30f;
            u32 best_i = 0;
            for (u32 i = 0; i < nc; i++) {
                f32 dx = centers[i].pos.x - sx;
                f32 dy = centers[i].pos.y - sy;
                f32 d2 = dx * dx + dy * dy;
                if (d2 < best_d2) { best_d2 = d2; best_i = i; }
            }

            f32 e;
            if (centers[best_i].water) {
                e = 0.0f;
            } else {
                e = centers[best_i].elevation;
                if (e < 0.0f) e = 0.0f;
                if (e > 1.0f) e = 1.0f;
            }
            out_heights[y * w + x] = e;
        }
    }
    return true;
}
```

- [ ] **Step 1.5: Wire `mg_heightmap.c` into the static library**

Modify `CMakeLists.txt`. Inside the `add_library(mapgenq STATIC ...)` source list (currently 9 sources ending in `third_party/delaunator-c/delaunator.c`), add `src/mg_heightmap.c`. Result:

```cmake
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
```

- [ ] **Step 1.6: Re-export via the umbrella header**

Modify `include/mapgenq/mg.h`. After the existing `#include "mg_raster.h"` line, add:

```c
#include "mg_heightmap.h"
```

- [ ] **Step 1.7: Build and run the smoke test**

Run:

```bash
cmake --build build -j
./build/mg_smoke_test
```

Expected: prints `OK: ... centers, ... corners, ... edges, ... land, ... river edges` and exits 0.

- [ ] **Step 1.8: Commit**

```bash
git add include/mapgenq/mg.h include/mapgenq/mg_heightmap.h src/mg_heightmap.c CMakeLists.txt tests/mg_smoke_test.c
git commit -m "feat: add mg_sample_heightmap helper

New public function for sampling the Voronoi graph onto a regular
NxN grid. Used by the upcoming 3D demo. Linear-scan nearest-center,
heights clamped to [0,1], water cells produce 0. Smoke test extended
to assert range and non-trivial land coverage."
```

---

## Task 2: Vendor cimgui and add `MAPGENQ_BUILD_EXAMPLES` option

**Files:**
- Create: `third_party/cimgui/` (submodule)
- Create: `third_party/cimgui/imgui/` (nested submodule, added by parent)
- Create: `examples/CMakeLists.txt`
- Modify: `CMakeLists.txt`
- Modify: `.gitmodules` (auto-managed by `git submodule add`)

- [ ] **Step 2.1: Add cimgui as a submodule**

Run:

```bash
git submodule add https://github.com/cimgui/cimgui.git third_party/cimgui
git submodule update --init --recursive third_party/cimgui
```

The `--recursive` clone pulls cimgui's nested `imgui` submodule. Verify both exist:

```bash
ls third_party/cimgui/cimgui.cpp third_party/cimgui/imgui/imgui.cpp
```

Expected: both files exist.

- [ ] **Step 2.2: Add the `MAPGENQ_BUILD_EXAMPLES` option**

Modify `CMakeLists.txt`. After the `if(MAPGENQ_BUILD_TESTS) ... endif()` block (currently around line 32-37), add:

```cmake
option(MAPGENQ_BUILD_EXAMPLES "Build example demos (requires SDL3 and OpenGL)" OFF)

if(MAPGENQ_BUILD_EXAMPLES)
    if(NOT (SDL3_FOUND OR TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static))
        message(FATAL_ERROR "MAPGENQ_BUILD_EXAMPLES=ON but SDL3 not found")
    endif()
    enable_language(CXX)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    add_subdirectory(examples)
endif()
```

- [ ] **Step 2.3: Create a minimal `examples/CMakeLists.txt` that builds nothing yet**

Write `examples/CMakeLists.txt`:

```cmake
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
    IMGUI_IMPL_OPENGL_LOADER_CUSTOM
)

if(TARGET SDL3::SDL3-static)
    target_link_libraries(cimgui_demo PUBLIC SDL3::SDL3-static)
else()
    target_link_libraries(cimgui_demo PUBLIC SDL3::SDL3)
endif()
```

`IMGUI_IMPL_OPENGL_LOADER_CUSTOM` tells imgui's OpenGL3 backend that we're providing GL function pointers ourselves; without it, the backend tries to pull in glad/glew. The `imgui_impl_opengl3` source includes `imgui_impl_opengl3_loader.h` only if no custom loader is defined — see imgui docs.

- [ ] **Step 2.4: Verify the configure step succeeds with the option on**

Run:

```bash
cmake -B build-demo -DMAPGENQ_BUILD_EXAMPLES=ON
```

Expected: configures successfully, prints `mapgenq: building SDL3 adapter target` and proceeds without error. SDL3 must already be installed system-wide or via vcpkg/cmake-package for `find_package(SDL3)` to succeed. If not, install SDL3 first.

- [ ] **Step 2.5: Verify cimgui_demo builds**

Run:

```bash
cmake --build build-demo --target cimgui_demo -j
```

Expected: builds without errors.

- [ ] **Step 2.6: Commit**

```bash
git add .gitmodules third_party/cimgui CMakeLists.txt examples/CMakeLists.txt
git commit -m "build: vendor cimgui + add MAPGENQ_BUILD_EXAMPLES option

cimgui (and its nested imgui submodule) live under third_party/cimgui.
Examples are gated behind MAPGENQ_BUILD_EXAMPLES=OFF and built into a
single cimgui_demo static lib that bundles the SDL3, SDLRenderer3, and
OpenGL3 imgui backends. IMGUI_IMPL_OPENGL_LOADER_CUSTOM avoids pulling
in glad/glew - we load GL via SDL_GL_GetProcAddress."
```

---

## Task 3: Shared map-controls panel

**Files:**
- Create: `examples/common/mg_panel.h`
- Create: `examples/common/mg_panel.c`

- [ ] **Step 3.1: Create `mg_panel.h`**

Write `examples/common/mg_panel.h`:

```c
#ifndef MAPGENQ_DEMO_PANEL_H
#define MAPGENQ_DEMO_PANEL_H

#include <mapgenq/mg.h>

typedef struct {
    bool show_wireframe;   // 3D demo only; ignored by 2D
    bool auto_regenerate;  // regenerate every frame a slider changes
} MgPanelState;

// Draws the controls inside the caller's igBegin/igEnd window.
// Returns true if the user changed any param that should trigger
// regeneration (or pressed the explicit "Redraw the Map" button).
bool mg_panel_draw_map_controls(Map *map, MgPanelState *state);

#endif
```

- [ ] **Step 3.2: Create `mg_panel.c`**

Write `examples/common/mg_panel.c`. This is a port of `mg_map_imgui_controls` from `../ProceduralAdventure/src/mapgen/mg_map.c`, generalized to handle the auto-regenerate flag and a "View" section the 3D demo uses.

```c
#include "mg_panel.h"

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"

bool mg_panel_draw_map_controls(Map *map, MgPanelState *state) {
    bool changed = false;
    bool regenerate_now = false;
    MapParams *p = &map->params;

    igSeparatorText("Cartographer's Table");

    int seed_i = (int)p->seed;
    if (igSliderInt("Seed", &seed_i, 0, 1000, "%d", 0)) {
        p->seed = (u32)seed_i; changed = true;
    }

    int sites_i = (int)p->site_count;
    if (igSliderInt("Sites", &sites_i, 100, 20000, "%d", 0)) {
        p->site_count = (u32)sites_i; changed = true;
    }

    if (igSliderFloat("Noise Freq", &p->noise_freq, 0.5f, 10.0f, "%.1f", 0))
        changed = true;
    if (igSliderInt("Octaves", &p->noise_octaves, 1, 8, "%d", 0))
        changed = true;
    if (igSliderFloat("Noise Gain", &p->noise_gain, 0.1f, 0.9f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Radial Falloff", &p->radial_falloff, 0.0f, 3.0f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Radial Power", &p->radial_power, 0.5f, 5.0f, "%.1f", 0))
        changed = true;
    if (igSliderFloat("Land Threshold", &p->land_threshold, -0.5f, 0.5f, "%.2f", 0))
        changed = true;

    igSeparatorText("Waterways");
    int rivers_i = (int)p->num_rivers;
    if (igSliderInt("Num Rivers", &rivers_i, 0, 50, "%d", 0)) {
        p->num_rivers = (u32)rivers_i; changed = true;
    }
    if (igSliderFloat("River Min Elev", &p->river_min_elev, 0.2f, 0.9f, "%.2f", 0))
        changed = true;

    igSeparatorText("Peaks & Valleys");
    if (igSliderFloat("Elev Gamma", &p->elevation_gamma, 0.2f, 3.0f, "%.2f", 0))
        changed = true;
    if (igSliderFloat("Snow Threshold", &p->snow_threshold, 0.3f, 1.0f, "%.2f", 0))
        changed = true;

    igSeparatorText("View");
    igCheckbox("Auto-regenerate", &state->auto_regenerate);
    igCheckbox("Wireframe (3D only)", &state->show_wireframe);

    igSpacing();
    if (igButton("Redraw the Map", (ImVec2){0, 0}))
        regenerate_now = true;

    return regenerate_now || (changed && state->auto_regenerate);
}
```

Note: PA's port uses `(ImVec2_c){0, 0}`; modern cimgui exposes `ImVec2` directly via `CIMGUI_DEFINE_ENUMS_AND_STRUCTS`. If the build fails on `ImVec2`, swap to `ImVec2_c` and re-build.

- [ ] **Step 3.3: Commit (sources only — they get pulled in by the demo targets in later tasks)**

```bash
git add examples/common/mg_panel.h examples/common/mg_panel.c
git commit -m "examples: add shared map-controls panel

Ported from ProceduralAdventure's mg_map_imgui_controls. Caller
owns the igBegin/igEnd; this just draws the slider widgets. Adds
auto-regenerate and wireframe toggles via MgPanelState; the 2D
demo ignores wireframe."
```

---

## Task 4: 2D demo

**Files:**
- Create: `examples/demo_2d/main.c`
- Modify: `examples/CMakeLists.txt`

- [ ] **Step 4.1: Write `examples/demo_2d/main.c`**

```c
#include <SDL3/SDL.h>
#include <mapgenq/mg.h>
#include <mapgenq/mg_sdl3.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_sdlrenderer3.h"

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
    ImGuiIO *io = igGetIO();
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    igStyleColorsDark(NULL);
    ImGui_ImplSDL3_InitForSDLRenderer(win, ren);
    ImGui_ImplSDLRenderer3_Init(ren);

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
            ImGui_ImplSDL3_ProcessEvent(&ev);
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) running = false;
        }

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        igNewFrame();

        igBegin("Map Controls", NULL, 0);
        bool regen = mg_panel_draw_map_controls(&map, &panel);
        igEnd();

        if (regen) {
            mg_map_generate(&map);
            // mg_upload_texture re-locks/unlocks the existing texture in place.
            mg_upload_texture(&map, ren, &tex);
        }

        igRender();

        SDL_SetRenderDrawColor(ren, 24, 24, 28, 255);
        SDL_RenderClear(ren);

        int ww, wh;
        SDL_GetWindowSize(win, &ww, &wh);
        SDL_FRect dst;
        compute_letterbox(ww, wh, (int)map.params.raster_w, (int)map.params.raster_h, &dst);
        SDL_RenderTexture(ren, tex, NULL, &dst);

        ImGui_ImplSDLRenderer3_RenderDrawData(igGetDrawData(), ren);
        SDL_RenderPresent(ren);
    }

    if (tex) SDL_DestroyTexture(tex);
    mg_map_free(&map);
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    igDestroyContext(NULL);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
```

- [ ] **Step 4.2: Add the 2D demo target to `examples/CMakeLists.txt`**

Append to `examples/CMakeLists.txt`:

```cmake
# 2D demo: SDL_Renderer + cimgui (SDLRenderer3 backend).
add_executable(mapgenq_demo_2d
    demo_2d/main.c
    common/mg_panel.c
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
```

- [ ] **Step 4.3: Build the demo**

Run:

```bash
cmake --build build-demo --target mapgenq_demo_2d -j
```

Expected: builds without errors. Resulting binary: `build-demo/examples/mapgenq_demo_2d`.

- [ ] **Step 4.4: Manual smoke run**

Run:

```bash
./build-demo/examples/mapgenq_demo_2d
```

Verify:
- Window opens at 1280x720, titled `mapgenq 2D demo`.
- Map texture (the rasterized island) is letterboxed in the window.
- "Map Controls" panel renders with all sliders.
- Dragging the **Seed** slider with Auto-regenerate ON regenerates the map live.
- With Auto-regenerate OFF, sliders update params but the map only redraws on **Redraw the Map**.
- Esc or window-close exits cleanly (no crash, no leaked stderr).

- [ ] **Step 4.5: Commit**

```bash
git add examples/demo_2d/main.c examples/CMakeLists.txt
git commit -m "examples: add 2D demo (SDL3 + SDL_Renderer + cimgui)

Standalone equivalent of ProceduralAdventure's cartographer's
table - sliders re-run mg_map_generate, mg_upload_texture re-blits
into the streaming SDL_Texture, no game state. Letterboxes the
texture into a resizable window."
```

---

## Task 5: Orbit camera module

**Files:**
- Create: `examples/demo_3d/camera.h`
- Create: `examples/demo_3d/camera.c`

- [ ] **Step 5.1: Write `examples/demo_3d/camera.h`**

```c
#ifndef MAPGENQ_DEMO3D_CAMERA_H
#define MAPGENQ_DEMO3D_CAMERA_H

typedef struct {
    float azimuth;     // radians, around world Y
    float elevation;   // radians, clamped to (-pi/2 + eps, pi/2 - eps)
    float distance;    // clamped to [min_distance, max_distance]
    float min_distance, max_distance;
    float target[3];   // look-at point
} OrbitCamera;

// Initialize with sane defaults for an [-1, 1] x [-1, 1] terrain extent.
void orbit_camera_init(OrbitCamera *c);

// Mouse drag (in pixels) rotates: dx -> azimuth, dy -> elevation.
void orbit_camera_drag(OrbitCamera *c, float dx_px, float dy_px);

// Scroll wheel zooms; positive = zoom in, negative = zoom out.
void orbit_camera_zoom(OrbitCamera *c, float scroll_delta);

// Compute eye position (world-space) from current spherical params.
void orbit_camera_eye(const OrbitCamera *c, float out_eye[3]);

// Build a 4x4 column-major view matrix (right-handed look-at).
void orbit_camera_view(const OrbitCamera *c, float out_m[16]);

// Build a 4x4 column-major perspective projection matrix.
// fovy in radians, aspect = w/h, near/far in world units.
void perspective_matrix(float fovy, float aspect, float znear, float zfar, float out_m[16]);

#endif
```

- [ ] **Step 5.2: Write `examples/demo_3d/camera.c`**

```c
#include "camera.h"
#include <math.h>

static const float PI = 3.14159265358979323846f;
static const float ELEV_EPS = 0.01f;

static void v3_sub(const float a[3], const float b[3], float o[3]) {
    o[0]=a[0]-b[0]; o[1]=a[1]-b[1]; o[2]=a[2]-b[2];
}
static void v3_norm(float v[3]) {
    float l = sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);
    if (l > 1e-8f) { v[0]/=l; v[1]/=l; v[2]/=l; }
}
static void v3_cross(const float a[3], const float b[3], float o[3]) {
    o[0] = a[1]*b[2] - a[2]*b[1];
    o[1] = a[2]*b[0] - a[0]*b[2];
    o[2] = a[0]*b[1] - a[1]*b[0];
}
static float v3_dot(const float a[3], const float b[3]) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}

void orbit_camera_init(OrbitCamera *c) {
    c->azimuth      = PI * 0.25f;
    c->elevation    = PI * 0.30f;
    c->distance     = 2.5f;
    c->min_distance = 0.4f;
    c->max_distance = 8.0f;
    c->target[0] = 0.0f; c->target[1] = 0.0f; c->target[2] = 0.0f;
}

void orbit_camera_drag(OrbitCamera *c, float dx_px, float dy_px) {
    const float k = 0.005f; // radians per pixel
    c->azimuth   += dx_px * k;
    c->elevation += dy_px * k;
    if (c->elevation >  PI*0.5f - ELEV_EPS) c->elevation =  PI*0.5f - ELEV_EPS;
    if (c->elevation < -PI*0.5f + ELEV_EPS) c->elevation = -PI*0.5f + ELEV_EPS;
}

void orbit_camera_zoom(OrbitCamera *c, float scroll_delta) {
    // Multiplicative zoom: each notch scales distance by ~0.9 / 1.1.
    float factor = (scroll_delta > 0.0f) ? 0.9f : 1.1f;
    int n = (int)fabsf(scroll_delta);
    if (n < 1) n = 1;
    for (int i = 0; i < n; i++) c->distance *= factor;
    if (c->distance < c->min_distance) c->distance = c->min_distance;
    if (c->distance > c->max_distance) c->distance = c->max_distance;
}

void orbit_camera_eye(const OrbitCamera *c, float out_eye[3]) {
    float ce = cosf(c->elevation), se = sinf(c->elevation);
    float ca = cosf(c->azimuth),   sa = sinf(c->azimuth);
    out_eye[0] = c->target[0] + c->distance * ce * sa;
    out_eye[1] = c->target[1] + c->distance * se;
    out_eye[2] = c->target[2] + c->distance * ce * ca;
}

void orbit_camera_view(const OrbitCamera *c, float out_m[16]) {
    float eye[3]; orbit_camera_eye(c, eye);
    float up[3] = {0.0f, 1.0f, 0.0f};

    float f[3]; v3_sub(c->target, eye, f); v3_norm(f);
    float s[3]; v3_cross(f, up, s); v3_norm(s);
    float u[3]; v3_cross(s, f, u);

    out_m[0] =  s[0]; out_m[4] =  s[1]; out_m[8]  =  s[2]; out_m[12] = -v3_dot(s, eye);
    out_m[1] =  u[0]; out_m[5] =  u[1]; out_m[9]  =  u[2]; out_m[13] = -v3_dot(u, eye);
    out_m[2] = -f[0]; out_m[6] = -f[1]; out_m[10] = -f[2]; out_m[14] =  v3_dot(f, eye);
    out_m[3] =  0.0f; out_m[7] =  0.0f; out_m[11] =  0.0f; out_m[15] =  1.0f;
}

void perspective_matrix(float fovy, float aspect, float znear, float zfar, float out_m[16]) {
    float f = 1.0f / tanf(fovy * 0.5f);
    for (int i = 0; i < 16; i++) out_m[i] = 0.0f;
    out_m[0]  = f / aspect;
    out_m[5]  = f;
    out_m[10] = (zfar + znear) / (znear - zfar);
    out_m[11] = -1.0f;
    out_m[14] = (2.0f * zfar * znear) / (znear - zfar);
}
```

- [ ] **Step 5.3: Commit**

```bash
git add examples/demo_3d/camera.h examples/demo_3d/camera.c
git commit -m "examples/3d: orbit camera + view/projection matrices

Spherical (azimuth/elevation/distance) camera with mouse-drag rotate
and scroll zoom. Pure C, no GLM - hand-built look-at and perspective
matrices. Elevation clamped just inside the poles to avoid look-at
degeneracy."
```

---

## Task 6: Embedded shaders

**Files:**
- Create: `examples/demo_3d/shaders/terrain.vert`
- Create: `examples/demo_3d/shaders/terrain.frag`
- Create: `examples/cmake/embed_shader.cmake`
- Modify: `examples/CMakeLists.txt`

- [ ] **Step 6.1: Write `examples/demo_3d/shaders/terrain.vert`**

```glsl
#version 330 core

layout(location = 0) in vec3 a_pos;   // x, y(=raw height), z
layout(location = 1) in vec2 a_uv;

uniform mat4 u_view;
uniform mat4 u_proj;
uniform float u_height_scale;

out vec3 v_world_pos;
out vec2 v_uv;

void main() {
    vec3 wp = vec3(a_pos.x, a_pos.y * u_height_scale, a_pos.z);
    v_world_pos = wp;
    v_uv = a_uv;
    gl_Position = u_proj * u_view * vec4(wp, 1.0);
}
```

- [ ] **Step 6.2: Write `examples/demo_3d/shaders/terrain.frag`**

```glsl
#version 330 core

in vec3 v_world_pos;
in vec2 v_uv;

uniform sampler2D u_raster;
uniform vec3 u_light_dir;     // unit vector, world space, pointing FROM light
uniform int  u_wireframe;     // 0 = textured, 1 = flat color

out vec4 frag_color;

void main() {
    if (u_wireframe == 1) {
        frag_color = vec4(0.05, 0.05, 0.05, 1.0);
        return;
    }
    // Approximate normal from screen-space derivatives of world position.
    vec3 dx = dFdx(v_world_pos);
    vec3 dy = dFdy(v_world_pos);
    vec3 n  = normalize(cross(dx, dy));
    if (n.y < 0.0) n = -n;

    vec3 albedo = texture(u_raster, v_uv).rgb;
    float lambert = max(dot(n, -u_light_dir), 0.0);
    float ambient = 0.35;
    vec3 lit = albedo * (ambient + (1.0 - ambient) * lambert);
    frag_color = vec4(lit, 1.0);
}
```

- [ ] **Step 6.3: Write the CMake embedding helper**

Create `examples/cmake/embed_shader.cmake`:

```cmake
# embed_text_file(SOURCE OUTPUT VAR_NAME)
# Reads SOURCE and writes a C header to OUTPUT containing:
#   static const char *VAR_NAME = "...escaped contents...";
function(embed_text_file SOURCE OUTPUT VAR_NAME)
    file(READ ${SOURCE} CONTENT)
    string(REPLACE "\\" "\\\\" CONTENT "${CONTENT}")
    string(REPLACE "\"" "\\\"" CONTENT "${CONTENT}")
    string(REPLACE "\n" "\\n\"\n\"" CONTENT "${CONTENT}")
    file(WRITE ${OUTPUT} "static const char *${VAR_NAME} =\n\"${CONTENT}\";\n")
endfunction()
```

- [ ] **Step 6.4: Wire shader embedding into `examples/CMakeLists.txt`**

Append to `examples/CMakeLists.txt` (above the eventual `add_executable(mapgenq_demo_3d ...)` you'll add in Task 8):

```cmake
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
```

- [ ] **Step 6.5: Write the runner script the custom command invokes**

Create `examples/cmake/embed_shaders_run.cmake`:

```cmake
include(${CMAKE_CURRENT_LIST_DIR}/embed_shader.cmake)

set(_TMP1 "${EMBED_OUT}.vert.tmp")
set(_TMP2 "${EMBED_OUT}.frag.tmp")

embed_text_file(${EMBED_VERT_SRC} ${_TMP1} TERRAIN_VERT_SRC)
embed_text_file(${EMBED_FRAG_SRC} ${_TMP2} TERRAIN_FRAG_SRC)

file(READ ${_TMP1} _A)
file(READ ${_TMP2} _B)
file(WRITE ${EMBED_OUT}
"#ifndef MAPGENQ_DEMO3D_SHADERS_H
#define MAPGENQ_DEMO3D_SHADERS_H

${_A}
${_B}
#endif
")
file(REMOVE ${_TMP1} ${_TMP2})
```

- [ ] **Step 6.6: Verify shader generation**

Run:

```bash
cmake --build build-demo --target demo_3d_shaders -j
cat build-demo/examples/demo_3d_gen/shaders.h | head -20
```

Expected: a header beginning with `#ifndef MAPGENQ_DEMO3D_SHADERS_H`, two `static const char *TERRAIN_VERT_SRC = "..."`-style declarations.

- [ ] **Step 6.7: Commit**

```bash
git add examples/demo_3d/shaders/terrain.vert examples/demo_3d/shaders/terrain.frag examples/cmake/embed_shader.cmake examples/cmake/embed_shaders_run.cmake examples/CMakeLists.txt
git commit -m "examples/3d: GLSL shaders + CMake embedding

terrain.vert/.frag get embedded into shaders.h at build time via a
small CMake helper. Vertex shader applies u_height_scale uniform so
the panel can change vertical exaggeration without VBO re-uploads.
Fragment shader does Lambert + ambient with screen-space-derivative
normals, plus a wireframe pass that outputs flat dark gray."
```

---

## Task 7: Terrain GL module

**Files:**
- Create: `examples/demo_3d/terrain.h`
- Create: `examples/demo_3d/terrain.c`

- [ ] **Step 7.1: Write `examples/demo_3d/terrain.h`**

```c
#ifndef MAPGENQ_DEMO3D_TERRAIN_H
#define MAPGENQ_DEMO3D_TERRAIN_H

#include <mapgenq/mg.h>

typedef struct Terrain Terrain;

// Allocate. grid_n = vertices per side (so grid_n*grid_n quads).
// Returns NULL on init failure (logs to stderr).
Terrain *terrain_create(unsigned grid_n);
void     terrain_destroy(Terrain *t);

// Re-upload vertex Y values from a heights array (size grid_n*grid_n,
// values in [0,1]).
void terrain_upload_heights(Terrain *t, const float *heights);

// Re-upload the RGBA raster as the terrain's diffuse texture.
void terrain_upload_raster(Terrain *t, const Map *map);

// Draw using current GL state. Caller binds the program + sets uniforms
// before calling. Pass true to do a wireframe overlay pass.
void terrain_draw(const Terrain *t, int wireframe);

// Compile and link the embedded vertex/fragment shaders.
// Returns the GL program id (>0) or 0 on failure.
unsigned terrain_make_program(void);

// Convenience wrappers around glGetUniformLocation for the standard set.
typedef struct {
    int u_view, u_proj, u_height_scale, u_raster, u_light_dir, u_wireframe;
} TerrainUniforms;
void terrain_lookup_uniforms(unsigned program, TerrainUniforms *out);

// Initialize all GL function pointers via SDL_GL_GetProcAddress.
// Call once after the GL context is current, before any other terrain_*.
// Returns true on success.
int terrain_load_gl(void);

#endif
```

- [ ] **Step 7.2: Write `examples/demo_3d/terrain.c`**

This file holds the GL function-pointer table, mesh upload, draw, and shader compile/link. It is long; commit it as one unit.

```c
#include "terrain.h"
#include "shaders.h"

#include <SDL3/SDL.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* -------- Minimal GL types & enums (avoid <GL/gl.h> bloat) -------- */
typedef unsigned int   GLenum;
typedef unsigned int   GLuint;
typedef int            GLint;
typedef int            GLsizei;
typedef unsigned int   GLbitfield;
typedef float          GLfloat;
typedef unsigned char  GLboolean;
typedef char           GLchar;
typedef ptrdiff_t      GLsizeiptr;
typedef ptrdiff_t      GLintptr;

#define GL_FLOAT                          0x1406
#define GL_UNSIGNED_INT                   0x1405
#define GL_UNSIGNED_BYTE                  0x1401
#define GL_TRIANGLES                      0x0004
#define GL_ARRAY_BUFFER                   0x8892
#define GL_ELEMENT_ARRAY_BUFFER           0x8893
#define GL_STATIC_DRAW                    0x88E4
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_VERTEX_SHADER                  0x8B31
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_INFO_LOG_LENGTH                0x8B84
#define GL_TEXTURE_2D                     0x0DE1
#define GL_TEXTURE0                       0x84C0
#define GL_TEXTURE_MIN_FILTER             0x2801
#define GL_TEXTURE_MAG_FILTER             0x2800
#define GL_TEXTURE_WRAP_S                 0x2802
#define GL_TEXTURE_WRAP_T                 0x2803
#define GL_LINEAR                         0x2601
#define GL_CLAMP_TO_EDGE                  0x812F
#define GL_RGBA                           0x1908
#define GL_DEPTH_TEST                     0x0B71
#define GL_LESS                           0x0201
#define GL_COLOR_BUFFER_BIT               0x00004000
#define GL_DEPTH_BUFFER_BIT               0x00000100
#define GL_FRONT_AND_BACK                 0x0408
#define GL_LINE                           0x1B01
#define GL_FILL                           0x1B02
#define GL_FALSE                          0
#define GL_TRUE                           1

/* -------- Function pointer table -------- */
#define GL_FUNCS(X) \
    X(void,  glClear,                  (GLbitfield)) \
    X(void,  glClearColor,             (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void,  glViewport,               (GLint, GLint, GLsizei, GLsizei)) \
    X(void,  glEnable,                 (GLenum)) \
    X(void,  glDisable,                (GLenum)) \
    X(void,  glDepthFunc,              (GLenum)) \
    X(void,  glPolygonMode,            (GLenum, GLenum)) \
    X(void,  glDrawElements,           (GLenum, GLsizei, GLenum, const void*)) \
    X(GLuint,glCreateShader,           (GLenum)) \
    X(void,  glShaderSource,           (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
    X(void,  glCompileShader,          (GLuint)) \
    X(void,  glGetShaderiv,            (GLuint, GLenum, GLint*)) \
    X(void,  glGetShaderInfoLog,       (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void,  glDeleteShader,           (GLuint)) \
    X(GLuint,glCreateProgram,          (void)) \
    X(void,  glAttachShader,           (GLuint, GLuint)) \
    X(void,  glLinkProgram,            (GLuint)) \
    X(void,  glGetProgramiv,           (GLuint, GLenum, GLint*)) \
    X(void,  glGetProgramInfoLog,      (GLuint, GLsizei, GLsizei*, GLchar*)) \
    X(void,  glUseProgram,             (GLuint)) \
    X(void,  glDeleteProgram,          (GLuint)) \
    X(GLint, glGetUniformLocation,     (GLuint, const GLchar*)) \
    X(void,  glUniform1i,              (GLint, GLint)) \
    X(void,  glUniform1f,              (GLint, GLfloat)) \
    X(void,  glUniform3f,              (GLint, GLfloat, GLfloat, GLfloat)) \
    X(void,  glUniformMatrix4fv,       (GLint, GLsizei, GLboolean, const GLfloat*)) \
    X(void,  glGenVertexArrays,        (GLsizei, GLuint*)) \
    X(void,  glBindVertexArray,        (GLuint)) \
    X(void,  glDeleteVertexArrays,     (GLsizei, const GLuint*)) \
    X(void,  glGenBuffers,             (GLsizei, GLuint*)) \
    X(void,  glBindBuffer,             (GLenum, GLuint)) \
    X(void,  glBufferData,             (GLenum, GLsizeiptr, const void*, GLenum)) \
    X(void,  glBufferSubData,          (GLenum, GLintptr, GLsizeiptr, const void*)) \
    X(void,  glDeleteBuffers,          (GLsizei, const GLuint*)) \
    X(void,  glVertexAttribPointer,    (GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)) \
    X(void,  glEnableVertexAttribArray,(GLuint)) \
    X(void,  glGenTextures,            (GLsizei, GLuint*)) \
    X(void,  glBindTexture,            (GLenum, GLuint)) \
    X(void,  glTexImage2D,             (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)) \
    X(void,  glTexSubImage2D,          (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void*)) \
    X(void,  glTexParameteri,          (GLenum, GLenum, GLint)) \
    X(void,  glActiveTexture,          (GLenum)) \
    X(void,  glDeleteTextures,         (GLsizei, const GLuint*))

#define DECL_FN(ret, name, args) typedef ret (*PFN_##name) args; static PFN_##name name;
GL_FUNCS(DECL_FN)
#undef DECL_FN

int terrain_load_gl(void) {
#define LOAD_FN(ret, name, args) \
    name = (PFN_##name)SDL_GL_GetProcAddress(#name); \
    if (!name) { fprintf(stderr, "GL load failed: %s\n", #name); return 0; }
    GL_FUNCS(LOAD_FN)
#undef LOAD_FN
    return 1;
}

/* -------- Terrain object -------- */
struct Terrain {
    unsigned grid_n;
    unsigned vert_count;
    unsigned index_count;
    GLuint vao, vbo, ibo, tex;
    /* CPU-side scratch for vertex re-upload (positions only). */
    float *verts; /* layout: x, y, z, u, v -> 5 floats per vertex */
};

static void build_grid(Terrain *t) {
    const unsigned N = t->grid_n;
    t->vert_count  = N * N;
    t->index_count = (N - 1) * (N - 1) * 6;
    t->verts = (float *)calloc(t->vert_count * 5, sizeof(float));

    /* Lay out grid in [-1, 1] x [-1, 1] on the X/Z plane. y starts at 0. */
    for (unsigned y = 0; y < N; y++) {
        for (unsigned x = 0; x < N; x++) {
            float fx = (float)x / (float)(N - 1);
            float fy = (float)y / (float)(N - 1);
            float *v = &t->verts[(y * N + x) * 5];
            v[0] = fx * 2.0f - 1.0f; /* X */
            v[1] = 0.0f;             /* Y (height) */
            v[2] = fy * 2.0f - 1.0f; /* Z */
            v[3] = fx;               /* U */
            v[4] = fy;               /* V */
        }
    }

    unsigned *idx = (unsigned *)malloc(t->index_count * sizeof(unsigned));
    unsigned k = 0;
    for (unsigned y = 0; y + 1 < N; y++) {
        for (unsigned x = 0; x + 1 < N; x++) {
            unsigned a = y * N + x;
            unsigned b = a + 1;
            unsigned c = a + N;
            unsigned d = c + 1;
            idx[k++] = a; idx[k++] = c; idx[k++] = b;
            idx[k++] = b; idx[k++] = c; idx[k++] = d;
        }
    }

    glGenVertexArrays(1, &t->vao);
    glBindVertexArray(t->vao);

    glGenBuffers(1, &t->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, t->vbo);
    glBufferData(GL_ARRAY_BUFFER, t->vert_count * 5 * sizeof(float), t->verts, GL_DYNAMIC_DRAW);

    glGenBuffers(1, &t->ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, t->ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, t->index_count * sizeof(unsigned), idx, GL_STATIC_DRAW);
    free(idx);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (const void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (const void *)(3 * sizeof(float)));

    glBindVertexArray(0);
}

Terrain *terrain_create(unsigned grid_n) {
    if (grid_n < 2) return NULL;
    Terrain *t = (Terrain *)calloc(1, sizeof(*t));
    t->grid_n = grid_n;
    build_grid(t);

    glGenTextures(1, &t->tex);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,    GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,    GL_CLAMP_TO_EDGE);
    return t;
}

void terrain_destroy(Terrain *t) {
    if (!t) return;
    glDeleteTextures(1, &t->tex);
    glDeleteBuffers(1, &t->vbo);
    glDeleteBuffers(1, &t->ibo);
    glDeleteVertexArrays(1, &t->vao);
    free(t->verts);
    free(t);
}

void terrain_upload_heights(Terrain *t, const float *heights) {
    const unsigned N = t->grid_n;
    for (unsigned i = 0; i < N * N; i++) {
        t->verts[i * 5 + 1] = heights[i];
    }
    glBindBuffer(GL_ARRAY_BUFFER, t->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, t->vert_count * 5 * sizeof(float), t->verts);
}

void terrain_upload_raster(Terrain *t, const Map *map) {
    glBindTexture(GL_TEXTURE_2D, t->tex);
    /* Re-creating storage is fine on raster_w/h change; otherwise glTexSubImage2D would also work. */
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 (int)map->params.raster_w, (int)map->params.raster_h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, map->pixels);
}

void terrain_draw(const Terrain *t, int wireframe) {
    glBindVertexArray(t->vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, t->tex);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDrawElements(GL_TRIANGLES, (int)t->index_count, GL_UNSIGNED_INT, NULL);
    if (wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glDrawElements(GL_TRIANGLES, (int)t->index_count, GL_UNSIGNED_INT, NULL);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }
    glBindVertexArray(0);
}

static GLuint compile_shader(GLenum stage, const char *src) {
    GLuint s = glCreateShader(stage);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = GL_FALSE;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetShaderInfoLog(s, sizeof(log), NULL, log);
        fprintf(stderr, "shader compile failed:\n%s\n", log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

unsigned terrain_make_program(void) {
    GLuint vs = compile_shader(GL_VERTEX_SHADER,   TERRAIN_VERT_SRC);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, TERRAIN_FRAG_SRC);
    if (!vs || !fs) return 0;
    GLuint p = glCreateProgram();
    glAttachShader(p, vs);
    glAttachShader(p, fs);
    glLinkProgram(p);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = GL_FALSE;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048] = {0};
        glGetProgramInfoLog(p, sizeof(log), NULL, log);
        fprintf(stderr, "program link failed:\n%s\n", log);
        glDeleteProgram(p);
        return 0;
    }
    return p;
}

void terrain_lookup_uniforms(unsigned program, TerrainUniforms *out) {
    out->u_view         = glGetUniformLocation(program, "u_view");
    out->u_proj         = glGetUniformLocation(program, "u_proj");
    out->u_height_scale = glGetUniformLocation(program, "u_height_scale");
    out->u_raster       = glGetUniformLocation(program, "u_raster");
    out->u_light_dir    = glGetUniformLocation(program, "u_light_dir");
    out->u_wireframe    = glGetUniformLocation(program, "u_wireframe");
}
```

- [ ] **Step 7.3: Commit (target wiring happens in Task 8)**

```bash
git add examples/demo_3d/terrain.h examples/demo_3d/terrain.c
git commit -m "examples/3d: terrain GL module

Self-contained GL pipeline: minimal type/enum subset, function-pointer
table loaded via SDL_GL_GetProcAddress, regular grid VBO/IBO with
separate height re-upload, RGBA texture upload, shader compile/link,
and a draw with optional wireframe overlay pass."
```

---

## Task 8: 3D demo main + integration

**Files:**
- Create: `examples/demo_3d/main.c`
- Modify: `examples/CMakeLists.txt`

- [ ] **Step 8.1: Write `examples/demo_3d/main.c`**

```c
#include <SDL3/SDL.h>
#include <mapgenq/mg.h>

#define CIMGUI_DEFINE_ENUMS_AND_STRUCTS
#include "cimgui.h"
#include "backends/imgui_impl_sdl3.h"
#include "backends/imgui_impl_opengl3.h"

#include "../common/mg_panel.h"
#include "camera.h"
#include "terrain.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define GRID_N 257   /* 256 quads per side */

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

    igCreateContext(NULL);
    ImGuiIO *io = igGetIO();
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    igStyleColorsDark(NULL);
    ImGui_ImplSDL3_InitForOpenGL(win, gl);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    /* Map */
    Map map; mg_map_init(&map);
    map.params.seed = (u32)(time(NULL) % 1001);
    mg_map_generate(&map);

    /* Heightmap + terrain */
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
    glClearColor(0.05f, 0.05f, 0.07f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    bool running = true;
    bool dragging = false;
    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            ImGui_ImplSDL3_ProcessEvent(&ev);

            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) running = false;

            /* Camera input only when imgui isn't capturing the mouse. */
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

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        igNewFrame();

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

        igRender();

        int ww, wh;
        SDL_GetWindowSizeInPixels(win, &ww, &wh);
        glViewport(0, 0, ww, wh);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float view[16], proj[16];
        orbit_camera_view(&cam, view);
        perspective_matrix(60.0f * 3.14159265f / 180.0f,
                           (float)ww / (float)wh, 0.05f, 50.0f, proj);

        glUseProgram(prog);
        glUniformMatrix4fv(u.u_view, 1, GL_FALSE, view);
        glUniformMatrix4fv(u.u_proj, 1, GL_FALSE, proj);
        glUniform1f(u.u_height_scale, height_scale);
        glUniform1i(u.u_raster, 0);
        glUniform3f(u.u_light_dir, -0.4f, -0.7f, -0.6f);
        glUniform1i(u.u_wireframe, 0);
        terrain_draw(terrain, 0);

        if (panel.show_wireframe) {
            glUniform1i(u.u_wireframe, 1);
            terrain_draw(terrain, 1);
        }

        ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData());
        SDL_GL_SwapWindow(win);
    }

    glDeleteProgram(prog);
    terrain_destroy(terrain);
    free(heights);
    mg_map_free(&map);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    igDestroyContext(NULL);
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
```

- [ ] **Step 8.2: Add the 3D demo target to `examples/CMakeLists.txt`**

Append to `examples/CMakeLists.txt`:

```cmake
find_package(OpenGL REQUIRED)

add_executable(mapgenq_demo_3d
    demo_3d/main.c
    demo_3d/camera.c
    demo_3d/terrain.c
    common/mg_panel.c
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
```

- [ ] **Step 8.3: Build the demo**

Run:

```bash
cmake --build build-demo --target mapgenq_demo_3d -j
```

Expected: builds without errors. Resulting binary: `build-demo/examples/mapgenq_demo_3d`.

- [ ] **Step 8.4: Manual smoke run**

Run:

```bash
./build-demo/examples/mapgenq_demo_3d
```

Verify:
- Window opens at 1280x720, titled `mapgenq 3D demo`. Background is dark.
- A 3D textured terrain mesh is visible, viewed from an elevated 3/4 angle.
- Left-click + drag (anywhere outside the panel) rotates the camera around the map; drag horizontally changes azimuth, drag vertically changes pitch.
- Mouse wheel zooms in/out; the camera does not zoom past the floor or beyond `max_distance`.
- "Map Controls" panel is functional. Dragging seed/sites/etc. with Auto-regenerate ON regenerates the mesh and texture. Without Auto-regen, `Redraw the Map` triggers it.
- `Wireframe (3D only)` checkbox overlays the mesh in dark gray.
- `Height Scale` slider exaggerates / flattens the terrain in real time without re-uploading the VBO.
- Mouse over the panel does not rotate the camera (imgui captures it).
- Esc or window-close exits cleanly.

- [ ] **Step 8.5: Build everything together as a final check**

Run:

```bash
cmake -B build-demo -DMAPGENQ_BUILD_EXAMPLES=ON -DMAPGENQ_BUILD_TESTS=ON
cmake --build build-demo -j
./build-demo/mg_smoke_test
```

Expected: smoke test passes; both demos exist as binaries.

- [ ] **Step 8.6: Commit**

```bash
git add examples/demo_3d/main.c examples/CMakeLists.txt
git commit -m "examples: add 3D OpenGL demo

SDL3 + OpenGL 3.3 core + cimgui (OpenGL3 backend). Heightfield mesh
sampled from the Voronoi graph onto a 257x257 grid, textured with
the existing RGBA raster. Orbit camera (mouse drag + scroll zoom)
gated by io->WantCaptureMouse so it doesn't fight the panel. Adds
a Height Scale slider that's a pure shader uniform - no VBO churn."
```

---

## Self-review notes (already applied)

- **Spec coverage:** Each spec section maps to one or more tasks. Library helper → Task 1; cimgui submodule + build option → Task 2; shared panel → Task 3; 2D demo → Task 4; orbit camera → Task 5; shaders + embedding → Task 6; terrain GL module → Task 7; 3D main + integration → Task 8.
- **Type consistency:** `MgPanelState`, `OrbitCamera`, `Terrain`, `TerrainUniforms` are defined in headers and used consistently in callers. `mg_sample_heightmap` signature is consistent across header, implementation, smoke test, and 3D `main.c`.
- **Cross-task references:** Task 8's `target_include_directories` references `SHADER_GEN_DIR` defined in Task 6 and `common/` from Task 3. Task 8's `add_dependencies` references the `demo_3d_shaders` custom target also defined in Task 6.
- **Risks called out:** SDL3 must be installed system-wide (or visible to `find_package(SDL3)`) before configuring with `MAPGENQ_BUILD_EXAMPLES=ON`. cimgui and imgui submodules must be initialized recursively. The `(ImVec2){0,0}` literal may need to become `(ImVec2_c){0,0}` depending on the cimgui version pulled — Step 3.2 calls this out.
