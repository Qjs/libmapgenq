#include <mapgenq/mg.h>
#include <stdio.h>
#include <stdlib.h>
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
