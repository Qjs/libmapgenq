#include <mapgenq/mg_sdl3.h>
#include <string.h>

void mg_upload_texture(const Map *map, SDL_Renderer *renderer, SDL_Texture **tex) {
    u32 w = map->params.raster_w;
    u32 h = map->params.raster_h;

    if (!*tex) {
        *tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                 SDL_TEXTUREACCESS_STREAMING, w, h);
    }

    void *px;
    int pitch;
    if (SDL_LockTexture(*tex, NULL, &px, &pitch)) {
        for (u32 y = 0; y < h; y++) {
            memcpy((u8*)px + y * pitch, map->pixels + y * w, w * sizeof(u32));
        }
        SDL_UnlockTexture(*tex);
    }
}
