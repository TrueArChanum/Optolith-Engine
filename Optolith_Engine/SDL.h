
// SDL.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdbool.h>
//NOTE: #include <SDL2/SDL.h> in config.h
//NOTE: #include <SDL2/SDL_image.h> in OpenGL_texture.c
#include <SDL2/SDL_mixer.h>
#include <SDL2/SDL_ttf.h>

typedef struct RuntimeConfig {
    int window_width;
    int window_height;
    int scale;
    int tile_size;
    bool fullscreen;

    int sound_volume_steps;   // 0–4
    int music_volume_steps;   // 0–4

    // NOTE: renderer mode switch
    bool use_depth;   // false = 2D, true = 2.5D
} RuntimeConfig;

extern RuntimeConfig g_cfg;              // 🖥️
extern SDL_GameController* g_controller; // 🎮

#define WINDOW_WIDTH    (g_cfg.window_width)
#define WINDOW_HEIGHT   (g_cfg.window_height)
#define SCALE           (g_cfg.scale)
#define TILE_SIZE       (g_cfg.tile_size)

enum {  MAX_SOUNDS      =   128,
        MAX_MUSIC       =   24 };

typedef struct {
    int x;
    int y;
    uint8_t duration;
    const char* symbol;   // NULL for sprite-based flashes
    bool useSprite;       // true → render from atlas
    int atlasIndex;       // e.g., 96 for Blaze
    Uint32 startTime;     // for anim timing
} FlashMarker;            // effects.c

typedef struct {
    const char* name;
    Mix_Chunk* chunk;
} SoundEntry;

typedef struct {
    const char* name;
    Mix_Music* track;
    void* data;        // raw memory buffer; needed to "free" stuff later
} MusicEntry;

extern struct AssetPack* g_assets;

extern TTF_Font* default_font;
extern void* default_font_mem;
extern SDL_RWops* default_font_rw;

// Initializes SDL, window, renderer, audio, font
bool sdl_init(const char* title, int width, int height);

// Shutdown SDL and cleanup
void sdl_shutdown();

// RuntimeConfig; Change Resolution
void apply_main_game_config(void);
void apply_shaia_config(void);
void apply_fullscreen_mode(void);
void apply_metzler_config(void);

// Sound caching
void preload_sound(const char* name, const char* path);
void play_sound(const char* name);
int play_sound_with_volume_and_pan(const char* name, int volume, Uint8 left, Uint8 right);
void play_sound_on_channel(const char* name, int channel);
void play_sound_looping(const char* name, int channel);
void free_sounds();
void preload_all_sounds();

// Music caching
void preload_music(const char* name, const char* path);
void play_music(const char* name);
void play_music_endless(const char* name);
void free_music();
void preload_all_music();

// Asset loader
SDL_Texture* load_texture(const char* path);
