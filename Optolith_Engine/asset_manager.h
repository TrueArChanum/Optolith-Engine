
//  asset_manager.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "asset_format.h"
#include "OpenGL_texture.h"
#include "asset_loader.h"
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>

void asset_manager_init(struct AssetPack* pack);
void asset_manager_shutdown(void);

// Texture API
GLTexture asset_load_texture(const char* name);

// Sound API
Mix_Chunk* asset_load_sound(const char* name);
Mix_Music* asset_load_music(const char* name,  void** out_data);

// Font API
//TTF_Font* asset_load_font(const char* name, int size);
TTF_Font* load_font(const char* path, int size);
void free_font(TTF_Font** font);

// Raw file API
uint8_t* asset_load_raw(const char* name, uint32_t* out_size);
