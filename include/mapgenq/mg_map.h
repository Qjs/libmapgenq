#ifndef MAPGENQ_MG_MAP_H
#define MAPGENQ_MG_MAP_H

#include "mg_types.h"

// Set default parameters.
void mg_map_init(Map *map);

// Generate (or regenerate) the full map pipeline.
void mg_map_generate(Map *map);

// Free all map resources.
void mg_map_free(Map *map);

#endif
