#ifndef MAPGENQ_MG_SDL3_H
#define MAPGENQ_MG_SDL3_H

#include <SDL3/SDL.h>
#include <mapgenq/mg.h>

// Upload the rasterized pixel buffer to an SDL streaming texture.
// Creates *tex if it is NULL.
void mg_upload_texture(const Map *map, SDL_Renderer *renderer, SDL_Texture **tex);

#endif
