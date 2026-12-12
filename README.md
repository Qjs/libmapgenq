# libmapgenq

Procedural island map generation in pure C. Voronoi-cell graph with
elevation, rivers, biomes, and an RGBA raster output. Originally extracted
from the [ProceduralAdventure](https://github.com/...) game.

## Targets

- `mapgenq` — pure C static library. Links only `libm`. No SDL, no UI.
- `mapgenq_sdl3` — optional adapter built with `-DMAPGENQ_BUILD_SDL3=ON` (or
  whenever the examples are built). Compiles the vendored SDL3 and provides
  `mg_upload_texture(...)` for streaming the pixel buffer into an `SDL_Texture`.
  A bare core build needs no SDL and does not compile it.

## Build

SDL3 is vendored as a git submodule. After cloning, run:

```sh
git submodule update --init --recursive
```

```sh
cmake -B build
cmake --build build -j
```

With smoke tests:

```sh
cmake -B build -DMAPGENQ_BUILD_TESTS=ON
cmake --build build -j
./build/mg_smoke_test
```

### Web build (Emscripten)

Builds the 2D demo to WebAssembly. Requires the emsdk to be installed and
activated (`emcmake` on PATH).

```sh
emcmake cmake -B build-web -DMAPGENQ_BUILD_EXAMPLES=ON
cmake --build build-web -j
emrun build-web/examples/mapgenq_demo_2d.html   # or: python -m http.server
```

Only the 2D demo is built for the web; the 3D OpenGL demo is native-only.

## Usage

```c
#include <mapgenq/mg.h>

Map map;
mg_map_init(&map);
map.params.seed = 42;
mg_map_generate(&map);
// map.pixels: RGBA u32 buffer of size raster_w * raster_h
mg_map_free(&map);
```

For SDL3 consumers:

```c
#include <mapgenq/mg_sdl3.h>

SDL_Texture *tex = NULL;
mg_upload_texture(&map, renderer, &tex);
```

## Consumer integration

Add as a CMake subdirectory:

```cmake
add_subdirectory(../libmapgenq libmapgenq_build)
target_link_libraries(my_app PRIVATE mapgenq mapgenq_sdl3)
```

## Layout

- `include/mapgenq/` — public headers
- `src/` — implementation
- `third_party/` — vendored deps (`delaunator-c`, `stb_perlin.h`)
- `tests/` — standalone smoke test

## License

MIT. See [LICENSE](LICENSE).
