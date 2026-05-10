#ifndef MAPGENQ_DEMO3D_TERRAIN_H
#define MAPGENQ_DEMO3D_TERRAIN_H

#include <mapgenq/mg.h>

typedef struct Terrain Terrain;

// Allocate. grid_n = vertices per side (so (grid_n - 1)^2 quads).
// Returns NULL on init failure (logs to stderr).
Terrain *terrain_create(unsigned grid_n);
void     terrain_destroy(Terrain *t);

// Re-upload vertex Y values from a heights array (size grid_n*grid_n,
// values in [0,1]).
void terrain_upload_heights(Terrain *t, const float *heights);

// Re-upload the RGBA raster as the terrain's diffuse texture.
void terrain_upload_raster(Terrain *t, const Map *map);

// Draw using current GL state. Caller binds the program + sets uniforms
// before calling. Pass non-zero to do a wireframe overlay pass after the
// filled pass.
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
// Returns 1 on success, 0 on failure.
int terrain_load_gl(void);

#endif
