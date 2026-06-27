# Building the libmapgenq 2D demo for the web

**Date:** 2026-06-27
**Status:** Approved

## Goal

Compile the existing `mapgenq_demo_2d` example to WebAssembly with Emscripten so
it runs in a browser, while keeping the native build working. The core
`mapgenq` library already cross-compiles to WASM cleanly; the work is providing
SDL3 for WASM, making the example's main loop browser-driven, and wiring the
build.

Scope is the **2D demo only**. The 3D OpenGL demo is explicitly out of scope for
this effort.

## Key decisions

- **SDL3 is vendored as a git submodule** at `third_party/SDL` and built from
  source via `add_subdirectory`. This is the **primary** source of SDL3 for
  **both native and web builds** — native no longer relies on a system SDL3
  install. Reproducible across platforms and toolchains.
- **Emscripten has no SDL3 port** (its bundled port is SDL2), so a source build
  is required regardless. Using the same source build natively keeps one code
  path.
- **2D only.** The SDL_Renderer3 backend maps onto WebGL automatically under
  Emscripten, so there are no manual GL/WebGL2 concerns. The 3D demo and its
  `find_package(OpenGL)` are disabled when targeting Emscripten.

## Changes

### 1. Vendor SDL3 (`third_party/SDL`)

- `git submodule add https://github.com/libsdl-org/SDL.git third_party/SDL`,
  pinned to a release tag in the 3.4.x line (matching the version the project
  has been developed against). Updates `.gitmodules`.

### 2. Root `CMakeLists.txt`

- Replace `find_package(SDL3 QUIET)` as the primary mechanism. Before the
  existing SDL3 target checks:
  - Set `SDL_STATIC=ON`, `SDL_SHARED=OFF`, `SDL_TEST=OFF`.
  - `add_subdirectory(third_party/SDL)`, which defines `SDL3::SDL3-static`.
  - If `third_party/SDL/CMakeLists.txt` is absent, fail with a clear message
    instructing the user to run `git submodule update --init --recursive`.
- Everything downstream already keys off `TARGET SDL3::SDL3-static`, so
  `mapgenq_sdl3` and the examples build unchanged once the target exists.

### 3. `examples/CMakeLists.txt`

- Guard the **3D demo**, `find_package(OpenGL)`, the `demo_3d_shaders` custom
  target, and the `imgui_impl_opengl3` backend source behind `if(NOT EMSCRIPTEN)`.
  The 3D demo is out of scope and `find_package(OpenGL)` fails under Emscripten.
- For `mapgenq_demo_2d` under Emscripten:
  - Emit `.html` via target property `SUFFIX ".html"`.
  - Add link options: `-sALLOW_MEMORY_GROWTH=1` and a generated HTML shell.
  - No texture/GL flags needed — SDL3's renderer selects a WebGL backend.

### 4. `examples/demo_2d/main.c`

- Extract the body of the `while (running)` loop into
  `static void frame(void *arg)` taking a small context struct (window,
  renderer, `Map`, `SDL_Texture *`, `MgPanelState`, running flag).
- Under `#ifdef __EMSCRIPTEN__`, include `<emscripten.h>` and drive the loop
  with `emscripten_set_main_loop_arg(frame, &ctx, 0, true)`. Otherwise keep the
  native `while (running) frame(&ctx);` loop.
- No behavioral change for the native build.

### 5. Build + serve workflow (documented in README)

```sh
# Web
emcmake cmake -B build-web -DMAPGENQ_BUILD_EXAMPLES=ON
cmake --build build-web -j
emrun build-web/examples/mapgenq_demo_2d.html   # or: python -m http.server

# Native (now also uses the vendored SDL3 submodule)
cmake -B build -DMAPGENQ_BUILD_EXAMPLES=ON
cmake --build build -j
```

## Success criteria

- Native configure + build succeed using the vendored SDL3 submodule (no
  dependency on a system SDL3 install).
- Web configure + build produce `mapgenq_demo_2d.{html,js,wasm}`.
- Loading the HTML in a browser shows the generated map with a working ImGui
  "Map Controls" panel, including regenerate.
- The 3D demo is cleanly skipped in the Emscripten build and still builds
  natively.

## Out of scope

- 3D OpenGL terrain demo on the web (WebGL2/GLES porting).
- Hosting/deployment beyond local serving.
- Optimizing WASM size or load time.
