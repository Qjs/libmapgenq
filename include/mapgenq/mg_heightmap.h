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
