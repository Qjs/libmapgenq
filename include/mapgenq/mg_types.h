#ifndef MAPGENQ_MG_TYPES_H
#define MAPGENQ_MG_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- Integer types ---- */
typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

typedef int8_t  s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

/* ---- Floating point ---- */
typedef float  f32;
typedef double f64;

typedef struct { f32 x, y; } Vec2;

typedef struct {
    Vec2  pos;
    f32   elevation;
    bool  water;
    bool  coast;
    bool  border;
    u32  *neighbors;   u32 num_neighbors;
    u32  *borders;     u32 num_borders;
    u32  *corners;     u32 num_corners;
} Center;

typedef struct {
    Vec2  pos;
    f32   elevation;
    bool  water;
    bool  coast;
    bool  border;
    u32  *adjacent;    u32 num_adjacent;
    u32  *touches;     u32 num_touches;
    u32  *protrudes;   u32 num_protrudes;
    u32   downslope;
} Corner;

typedef struct {
    u32  d0, d1;
    u32  v0, v1;
    bool border;
    u32  river;
} MapEdge;

typedef struct {
    Center  *centers;   u32 num_centers;
    Corner  *corners;   u32 num_corners;
    MapEdge *edges;     u32 num_edges;
    u32     *adj_buf;
} MapGraph;

typedef struct {
    u32  seed;
    u32  site_count;
    u32  raster_w, raster_h;
    f32  noise_freq;
    s32  noise_octaves;
    f32  noise_gain;
    f32  radial_falloff;
    f32  radial_power;
    f32  land_threshold;
    f32  elevation_gamma;
    f32  snow_threshold;
    bool boss_theme;
    u32  num_rivers;
    f32  river_min_elev;
} MapParams;

typedef struct {
    MapParams  params;
    MapGraph   graph;
    u32       *pixels;
    bool       lava_rivers;
    u8        *river_mask;
} Map;

#endif /* MAPGENQ_MG_TYPES_H */
