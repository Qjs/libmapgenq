#ifndef MAPGENQ_MG_RASTER_H
#define MAPGENQ_MG_RASTER_H

#include "mg_types.h"

// Rasterize the map graph to an RGBA pixel buffer.
// Allocates pixels in map if needed.
void mg_rasterize(Map *map);

#endif
