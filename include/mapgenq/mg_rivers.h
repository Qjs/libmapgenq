#ifndef MAPGENQ_MG_RIVERS_H
#define MAPGENQ_MG_RIVERS_H

#include "mg_types.h"

void mg_assign_rivers(MapGraph *graph, const MapParams *params, u32 seed);
void mg_rasterize_rivers(Map *map);

#endif
