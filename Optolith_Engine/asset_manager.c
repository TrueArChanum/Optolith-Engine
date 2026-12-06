
//  asset_manager.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "asset_manager.h"
#include "asset_loader.h"
#include <SDL2/SDL_image.h>

//HACK
// Default font storage (loaded from Assets.pak)
static uint8_t *default_font_mem = NULL;
static SDL_RWops *default_font_rw = NULL;





static struct AssetPack* g_pack = NULL;

void asset_manager_init(struct AssetPack* pack) {
    g_pack = pack;
}

void asset_manager_shutdown(void) {
    g_pack = NULL;
}

GLTexture asset_load_texture(const char* name) {

    // Strip "Assets/" prefix if present
    if (strncmp(name, "Assets/", 7) == 0)
        name += 7;

    uint32_t size = 0;
    uint8_t* data = asset_load(g_pack, name, &size);
    if (!data) {
        SDL_Log("❌ Missing texture asset: %s", name);
        return gl_get_fallback_white();
    }

    SDL_RWops* rw = SDL_RWFromConstMem(data, size);
    SDL_Surface* surf = IMG_Load_RW(rw, 1);
    free(data);

    if (!surf) {
        SDL_Log("❌ IMG_Load_RW failed for %s", name);
        return gl_get_fallback_white();
    }

    GLTexture tex = gl_create_texture_from_surface(surf);
    SDL_FreeSurface(surf);
    return tex;
}

Mix_Chunk* asset_load_sound(const char* name) {
    uint32_t size = 0;
    uint8_t* data = asset_load(g_pack, name, &size);
    if (!data) return NULL;

    SDL_RWops* rw = SDL_RWFromConstMem(data, size);
    Mix_Chunk* chunk = Mix_LoadWAV_RW(rw, 1);
    free(data);

    return chunk;
}

Mix_Music* asset_load_music(const char* name, void** out_data) {
    if (strncmp(name, "Assets/", 7) == 0)
        name += 7;

    uint32_t size = 0;
    uint8_t* data = asset_load(g_pack, name, &size);
    if (!data) return NULL;

    SDL_RWops* rw = SDL_RWFromConstMem(data, size);
    Mix_Music* mus = Mix_LoadMUS_RW(rw, 1);

    if (!mus) {
        free(data);
        return NULL;
    }

    *out_data = data;   // store buffer for later free
    return mus;
}

TTF_Font* load_font(const char* path, int size) {
    if (strncmp(path, "Assets/", 7) == 0)
        path += 7;

    uint32_t fsize = 0;
    uint8_t* data = asset_load(g_pack, path, &fsize);
    if (!data) {
        printf("❌ asset_load failed for font '%s'\n", path);
        return NULL;
    }

    SDL_RWops* rw = SDL_RWFromConstMem(data, fsize);
    if (!rw) {
        printf("❌ SDL_RWFromConstMem failed for font '%s'\n", path);
        free(data);
        return NULL;
    }

    // IMPORTANT: 0 → we keep RWops and free it ourselves
    TTF_Font* font = TTF_OpenFontRW(rw, 0, size);
    if (!font) {
        printf("❌ TTF_OpenFontRW failed for '%s': %s\n", path, TTF_GetError());
        SDL_FreeRW(rw);
        free(data);
        return NULL;
    }

    default_font_mem = data;
    default_font_rw  = rw;

    return font;
}

void free_font(TTF_Font** font) {
    if (font && *font) {
        TTF_CloseFont(*font);
        *font = NULL;
        printf("🧹 Freed Font\n");
    }

    if (default_font_rw) {
        SDL_FreeRW(default_font_rw);
        default_font_rw = NULL;
    }

    if (default_font_mem) {
        free(default_font_mem);
        default_font_mem = NULL;
        printf("🧹 Freed Font Memory\n");
    }
}

uint8_t* asset_load_raw(const char* name, uint32_t* out_size) {
    if (!g_pack) return NULL;
    return asset_load(g_pack, name, out_size);
}
