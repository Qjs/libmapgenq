#include "mg_map.h"
#include "mg_points.h"
#include "mg_mesh.h"
#include "mg_island.h"
#include "mg_elevation.h"
#include "mg_raster.h"
#include "mg_rivers.h"
#include <stdlib.h>
#include <string.h>

void mg_map_init(Map *map) {
    memset(map, 0, sizeof(*map));
    map->params = (MapParams){
        .seed           = 420,
        .site_count     = 16000,
        .raster_w       = 1024,
        .raster_h       = 1024,
        .noise_freq     = 3.0f,
        .noise_octaves  = 6,
        .noise_gain     = 0.35f,
        .radial_falloff = 0.40f,
        .radial_power   = 2.0f,
        .land_threshold = 0.45f,
        .elevation_gamma = 0.8f,
        .snow_threshold  = 0.75f,
        .boss_theme = false,
        .num_rivers     = 15,
        .river_min_elev = 0.55f,
    };
}

void mg_map_generate(Map *map) {
    mg_free_mesh(&map->graph);

    u32 actual_count = 0;
    f32 *coords = mg_generate_points(map->params.site_count, map->params.seed, &actual_count);
    if (!coords || actual_count < 3) {
        free(coords);
        return;
    }

    if (!mg_build_mesh(&map->graph, coords, actual_count)) {
        free(coords);
        return;
    }
    free(coords);

    mg_classify_island(&map->graph, &map->params);
    mg_assign_elevation(&map->graph, &map->params);
    mg_assign_rivers(&map->graph, &map->params, map->params.seed);
    mg_rasterize(map);
    mg_rasterize_rivers(map);
}

void mg_map_free(Map *map) {
    mg_free_mesh(&map->graph);
    free(map->pixels);
    map->pixels = NULL;
    free(map->river_mask);
    map->river_mask = NULL;
}
