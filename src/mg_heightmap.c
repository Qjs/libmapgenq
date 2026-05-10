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
