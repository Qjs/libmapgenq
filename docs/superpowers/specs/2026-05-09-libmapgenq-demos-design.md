# libmapgenq demos: 2D + 3D OpenGL

**Status:** approved (design phase)
**Date:** 2026-05-09

## Goal

Ship two example programs under `libmapgenq/examples/` that demonstrate the
library end-to-end:

- `mapgenq_demo_2d` — SDL3 + cimgui (SDL\_Renderer backend). Mirrors the
  cartographer's-table experience from `../ProceduralAdventure`: live sliders
  for the `MapParams` fields, regenerate-on-change, and the rasterized RGBA
  output blitted as an `SDL_Texture`.
- `mapgenq_demo_3d` — SDL3 + cimgui (OpenGL3 backend). Same controls, but the
  map is rendered as a 3D heightfield in OpenGL 3.3 core, textured with the
  existing raster. Orbit camera (mouse-drag + scroll zoom). Wireframe toggle.

Both demos are *demonstrations of the library in use*. They are not consumed
as a library themselves and they do not include any game-specific UI from
ProceduralAdventure.

## Settled choices

| Question | Choice |
|----------|--------|
| Window + UI stack | SDL3 + cimgui for both. 2D uses SDL\_Renderer; 3D uses SDL\_GL\_CreateContext + `imgui_impl_opengl3`. |
| cimgui source | Vendored as a git submodule under `third_party/cimgui` (with its nested `imgui/` submodule). |
| 3D heightfield source | New library helper `mg_sample_heightmap` that samples the Voronoi graph onto a regular NxN grid. |
| Sampling strategy | Linear-scan nearest-center per grid cell. `O(grid * sites)`, fine at demo scale. |
| 3D camera | Orbit only (azimuth/elevation/distance). Mouse drag rotates, scroll zooms. |
| OpenGL version | 3.3 core profile, GLSL 330. |
| Lighting | Lambert from screen-space derivatives (`dFdx`/`dFdy`) of position in the fragment shader. No CPU normal pass. |
| GL function loading | `SDL_GL_GetProcAddress` directly. No GLAD/GLEW. |
| Build gate | `MAPGENQ_BUILD_EXAMPLES=OFF` option in the top-level CMake, mirroring `MAPGENQ_BUILD_TESTS`. |
| Shader delivery | Embedded as C string literals via a CMake-generated `shaders.h`, so the demo binary has no working-directory dependency. |

## File layout

```
libmapgenq/
├── CMakeLists.txt                    # add MAPGENQ_BUILD_EXAMPLES option
├── include/mapgenq/
│   ├── mg.h                          # one new #include
│   └── mg_heightmap.h                # NEW: mg_sample_heightmap()
├── src/
│   └── mg_heightmap.c                # NEW
├── third_party/
│   └── cimgui/                       # NEW submodule (cimgui + imgui submodule)
└── examples/
    ├── CMakeLists.txt                # builds cimgui static lib + both demos
    ├── common/
    │   ├── mg_panel.h                # mg_panel_draw_map_controls(Map*, MgPanelState*)
    │   └── mg_panel.c                # ported from PA's mg_map_imgui_controls
    ├── demo_2d/
    │   └── main.c                    # SDL3 + SDL_Renderer + cimgui (SDL3 backend)
    └── demo_3d/
        ├── main.c                    # SDL3 + SDL_GL + cimgui (OpenGL3 backend)
        ├── camera.h
        ├── camera.c                  # orbit camera, view/proj matrix construction
        ├── terrain.h
        ├── terrain.c                 # build/upload VBO/IBO/VAO; raster -> GL texture
        └── shaders/
            ├── terrain.vert
            └── terrain.frag
```

Two new library files (`mg_heightmap.{h,c}`); everything else lives under
`examples/`. The panel is shared between both demos via `common/mg_panel.c`.
cimgui is built once as a static lib by `examples/CMakeLists.txt` and linked
into both demos.

## New library surface

```c
// include/mapgenq/mg_heightmap.h
#ifndef MAPGENQ_MG_HEIGHTMAP_H
#define MAPGENQ_MG_HEIGHTMAP_H

#include "mg_types.h"

// Sample the Voronoi graph onto a regular grid of size w*h.
// out_heights must point to w*h floats. Heights are in [0, 1] (clamped).
// Water cells contribute 0; land cells contribute their elevation.
//
// Sampling: for each grid cell center, find the nearest Center in the graph
// (linear scan; site_count is typically ~16k, demo-grade) and copy its
// elevation. Returns false on null/zero-size args.
bool mg_sample_heightmap(const MapGraph *graph, u32 w, u32 h, f32 *out_heights);

#endif
```

`mg.h` gets one new `#include "mg_heightmap.h"`. No other library changes.

Rationale for nearest-center over barycentric interpolation across Delaunay
triangles: a few dozen lines, zero failure modes, and produces a faceted-but-
honest terrain that visually matches the raster's biome boundaries.
Barycentric is nicer-looking but pulls in triangle-lookup machinery that's
irrelevant to the demo's point.

## Shared panel — `examples/common/mg_panel.{h,c}`

```c
typedef struct {
    bool show_wireframe;       // 3D demo only; ignored by 2D
    bool auto_regenerate;      // regenerate every frame a slider changes
} MgPanelState;

// Draws the controls inside whatever igBegin/igEnd window the caller owns.
// Returns true if the user changed any param that should trigger regeneration.
bool mg_panel_draw_map_controls(Map *map, MgPanelState *state);
```

The body is essentially `mg_map_imgui_controls` from PA verbatim — sliders for
seed, sites, noise freq/octaves/gain, radial falloff/power, land threshold,
rivers and river-min-elev, elevation gamma, snow threshold — plus a "View"
section the 3D demo cares about (wireframe toggle, auto-regenerate).

The panel does **not** call `igBegin`/`igEnd`. Each demo wraps it in its own
window so the panel stays composition-friendly. The 2D demo passes a
`MgPanelState*` and ignores `show_wireframe`.

## 2D demo — `examples/demo_2d/main.c`

Per-frame loop:

1. `SDL_PollEvent` → `ImGui_ImplSDL3_ProcessEvent`.
2. `ImGui_ImplSDLRenderer3_NewFrame` / `ImGui_ImplSDL3_NewFrame` / `igNewFrame`.
3. Side panel: `igBegin("Map Controls")` → `mg_panel_draw_map_controls(&map,
   &panel_state)` → `igEnd()`. If it returns true (or the explicit "Redraw"
   button was pressed): `mg_map_generate(&map)`, then re-call
   `mg_upload_texture` on the existing `SDL_Texture *`.
4. `SDL_RenderClear` → `SDL_RenderTexture(renderer, map_texture, NULL,
   &dst_rect)` (`dst_rect` letterboxes the texture into the window) →
   `ImGui_ImplSDLRenderer3_RenderDrawData(igGetDrawData(), renderer)` →
   `SDL_RenderPresent`.

Effectively a stripped PA: same `mg_upload_texture` adapter from
`mapgenq_sdl3`, same controls, no game state.

## 3D demo — `examples/demo_3d/`

### Window / context

`SDL_CreateWindow(..., SDL_WINDOW_OPENGL)` plus
`SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3)` /
`MINOR_VERSION = 3` /
`SDL_GL_CONTEXT_PROFILE_MASK = SDL_GL_CONTEXT_PROFILE_CORE`.

GL functions are loaded via `SDL_GL_GetProcAddress` into a small set of
function pointers (about 25 entries: VBO/IBO/VAO calls, shader/program calls,
texture, uniform setters, `glDrawElements`, `glClear`, `glViewport`,
`glPolygonMode`, `glEnable(GL_DEPTH_TEST)`). Lives in `terrain.c` as static
function-pointer globals — no GLAD/GLEW dependency.

### Per-frame loop

1. Events → `ImGui_ImplSDL3_ProcessEvent`. The orbit camera reads mouse and
   scroll **only when ImGui is not capturing the mouse** (`igGetIO()->
   WantCaptureMouse` guard). This prevents the camera from rotating while
   dragging sliders.
2. `ImGui_ImplOpenGL3_NewFrame` / `ImGui_ImplSDL3_NewFrame` / `igNewFrame`.
3. Panel (same `igBegin`/`igEnd` pattern as 2D). If the panel says
   regenerate: `mg_map_generate(&map)` →
   `mg_sample_heightmap(&map.graph, GRID_N, GRID_N, heights)` →
   `terrain_upload_heights(&terrain, heights, GRID_N)` (rebuilds VBO contents
   in place; the index buffer is built once at startup since topology is
   fixed).
4. Re-upload `map.pixels` into the existing GL texture (`glTexSubImage2D`).
   This is the OpenGL analog of `mg_upload_texture` and lives in `terrain.c`,
   *not* in the library — keeps the library SDL-only on the rendering side.
5. `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)` → bind program/VAO/
   texture → set uniforms (`u_view`, `u_proj`, `u_light_dir`,
   `u_height_scale`) → `glDrawElements(GL_TRIANGLES, ...)`. If wireframe is
   enabled, a second pass with `glPolygonMode(GL_LINE)` and a flat-color
   uniform branch.
6. `ImGui_ImplOpenGL3_RenderDrawData(igGetDrawData())` → `SDL_GL_SwapWindow`.

### Terrain mesh

A regular `(GRID_N+1) x (GRID_N+1)` grid of vertices, two triangles per cell.
Default `GRID_N = 256` (≈131k tris). Each vertex:

```c
typedef struct {
    float x, y, z;   // x, z in world units; y = raw height in [0, 1]
    float u, v;      // uv = grid coord / GRID_N (samples the raster texture)
} TerrainVertex;
```

`height_scale` is a uniform applied in the vertex shader, *not* baked into
the vertex data. That way the panel can adjust vertical exaggeration without
re-uploading the VBO.

Index buffer is built once at startup (topology is fixed). On regenerate the
whole VBO is rewritten via `glBufferSubData` — simpler than tracking dirty
ranges, and at 256x256 (~260k vertices, ~5 MB) bandwidth is a non-issue.

Normals are computed in the fragment shader from `dFdx(pos)` and `dFdy(pos)`
crossed — saves a CPU normal pass and the lighting is good enough for a demo.

### Camera

`camera.c` holds:

```c
typedef struct {
    float azimuth;     // radians, around world Y
    float elevation;   // radians, [-pi/2 + eps, pi/2 - eps]
    float distance;    // clamped to [min_d, max_d]
    float target[3];   // look-at point (map center)
} OrbitCamera;
```

Orbit math: spherical → cartesian for eye position, look-at to target.
Mouse drag updates azimuth/elevation. Scroll updates distance. View and
projection matrices are 4x4 floats built by hand (~40 lines of vector/matrix
code in `camera.c`). No GLM dependency.

### Shaders

`terrain.vert` does MVP transform, passes UV through. `terrain.frag` samples
the raster texture, computes a directional Lambert term from screen-space
derivatives of position, multiplies. Both shaders are embedded as C string
literals at build time via a CMake-generated `shaders.h` so the demo binary
has no runtime working-directory dependency.

## Build integration

Top-level `CMakeLists.txt` adds:

```cmake
option(MAPGENQ_BUILD_EXAMPLES "Build example demos (requires SDL3 and OpenGL)" OFF)
if(MAPGENQ_BUILD_EXAMPLES)
    if(NOT (SDL3_FOUND OR TARGET SDL3::SDL3 OR TARGET SDL3::SDL3-static))
        message(FATAL_ERROR "MAPGENQ_BUILD_EXAMPLES=ON but SDL3 not found")
    endif()
    add_subdirectory(examples)
endif()
```

`mg_heightmap.c` joins the `mapgenq` static library unconditionally — it's a
normal library source.

`examples/CMakeLists.txt`:

- Builds `cimgui_demo` static lib from `third_party/cimgui/cimgui.cpp`,
  `imgui/*.cpp` (core), `imgui/backends/imgui_impl_sdl3.cpp`,
  `imgui/backends/imgui_impl_sdlrenderer3.cpp`, and
  `imgui/backends/imgui_impl_opengl3.cpp`. Linked to `SDL3::SDL3` (or static
  variant). Mirrors PA's setup.
- `mapgenq_demo_2d` executable: `demo_2d/main.c` + `common/mg_panel.c`. Links
  `mapgenq`, `mapgenq_sdl3`, `cimgui_demo`, `SDL3::SDL3`.
- `mapgenq_demo_3d` executable: `demo_3d/*.c` + `common/mg_panel.c`. Links
  `mapgenq`, `cimgui_demo`, `SDL3::SDL3`, and uses `find_package(OpenGL
  REQUIRED)` → `OpenGL::GL`.
- A small CMake `add_custom_command` generates `shaders.h` from
  `demo_3d/shaders/terrain.vert` and `terrain.frag` (xxd-style C string
  embedding). The 3D demo includes the generated header.

## Error handling

The library code stays `void` / silent-on-failure as it is today.
`mg_map_generate` returns `void`; failures inside don't surface. The demos
add a thin layer:

- **SDL/GL init failures** (`SDL_Init`, `SDL_CreateWindow`,
  `SDL_GL_CreateContext`, `SDL_CreateRenderer`): log via `SDL_Log`, return 1
  from `main`. No partial-init recovery.
- **Shader compile/link failures** (3D only): log the info-log to stderr and
  abort with a non-zero exit. Anything else hides bugs during demo
  development.
- **`mg_sample_heightmap` returning false** (null args, zero size): treated
  as a programmer error in the demo — assert.
- **`mg_map_generate` produced no graph** (e.g., degenerate seed): the
  existing library silently produces an empty map. Demo doesn't try to
  detect this; the 2D texture will be black, the 3D mesh flat. Not worth
  special-casing for a demo.

No error popups in the imgui panel. Sliders are bounded so they can't
produce invalid params.

## Testing

- **`mg_smoke_test`** (existing) gets one addition: call `mg_sample_heightmap`
  after generate and assert that the output array falls in `[0, 1]` and that
  at least one sample is `> 0.05` (i.e., land was actually sampled).
- **Demos themselves** have no automated tests. Build verification is
  `cmake -B build -DMAPGENQ_BUILD_EXAMPLES=ON && cmake --build build`
  succeeds. Visual verification is a manual smoke checklist per demo:
  - 2D: window opens; panel renders; dragging seed slider regenerates the
    map; "Redraw" button regenerates; closing the window exits cleanly.
  - 3D: window opens; panel renders; orbit drag rotates; scroll zooms;
    wireframe toggle works; regenerate produces a different mesh; closing
    the window exits cleanly.

## Out of scope

- Web/Emscripten builds (libmapgenq has a `build-web/` directory, but the
  demos are not targeted at it for this iteration).
- Game-related UI from ProceduralAdventure (squad panel, player status,
  combat, etc.).
- A spatial index for `mg_sample_heightmap`. Linear scan is acceptable for
  demo scale.
- Promoting the panel into a `mapgenq_imgui` adapter target. May happen
  later; not now.
- Barycentric-interpolated heights from Delaunay triangles.
- Antialiasing/MSAA, shadow mapping, post-processing in the 3D demo.
