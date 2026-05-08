#include <mapgenq/mg.h>
#include <stdio.h>
#include <assert.h>

int main(void) {
    Map map;
    mg_map_init(&map);
    map.params.seed = 42;
    map.params.site_count = 2000;
    map.params.raster_w = 256;
    map.params.raster_h = 256;
    mg_map_generate(&map);

    // mg_generate_points uses a jittered grid, so num_centers is
    // ceil(sqrt(site_count))^2 — slightly above the requested count.
    assert(map.graph.num_centers >= map.params.site_count);
    assert(map.graph.num_corners > 0);
    assert(map.graph.num_edges > 0);
    assert(map.pixels != NULL);

    u32 land = 0;
    for (u32 i = 0; i < map.graph.num_centers; i++)
        if (!map.graph.centers[i].water) land++;
    assert(land > 0);

    u32 rivers = 0;
    for (u32 i = 0; i < map.graph.num_edges; i++)
        if (map.graph.edges[i].river > 0) rivers++;
    assert(rivers > 0);

    u32 first_pixel = map.pixels[0];
    u32 mid_pixel   = map.pixels[(256 * 256) / 2];
    u32 ncenters_1  = map.graph.num_centers;
    mg_map_free(&map);

    // Determinism: same seed → identical raster + same graph counts
    mg_map_init(&map);
    map.params.seed = 42;
    map.params.site_count = 2000;
    map.params.raster_w = 256;
    map.params.raster_h = 256;
    mg_map_generate(&map);
    assert(map.pixels[0] == first_pixel);
    assert(map.pixels[(256 * 256) / 2] == mid_pixel);
    assert(map.graph.num_centers == ncenters_1);

    printf("OK: %u centers, %u corners, %u edges, %u land, %u river edges\n",
           map.graph.num_centers, map.graph.num_corners,
           map.graph.num_edges, land, rivers);
    mg_map_free(&map);
    return 0;
}
