
//  gold_system.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef GOLD_SYSTEM_H
#define GOLD_SYSTEM_H

#include "rules.h"
#include "sprite_renderer.h"

enum {  MAX_GOLD_DROPS      =  128,
        MAX_FLOATING_TEXTS  =   64,
        GOLD_SPRITE_FRAMES  =    6 };

typedef struct AnimatedSprite {
    SpriteSheet* sheet;
    int frameCount;
    Uint32 frameDelay;
    int frameIndex;
    Uint32 timer;
} AnimatedSprite;

typedef struct {
    int tileX, tileY;
    int amount;
    bool collected;
    uint8_t spriteType; // 0 = coin, 1 = pile, 2 = chest
} GoldDrop;

typedef struct {
    int x, y;
    char text[32];
    int frameCount;
    SDL_Color color; // 🎨 Custom floating text color
} FloatingText;

// 🔹 Initialization
void init_gold_resources();

// 🔹 Core Systems
void spawn_gold_drop_at(int tile_x, int tile_y, int amount);

bool check_gold_pickup_for_unit(GameState* state, Kaempfer* k);
void update_gold_pickups(GameState* state);

void spawn_floating_text(int x, int y, const char* msg); // Default gold color
void spawn_colored_floating_text(int x, int y, const char* msg, SDL_Color color); // XP / other effects

// 🔹 Drawing
void update_gold_animations(void);
void draw_gold_drops_gl(void);
void draw_floating_texts_gl(void);
void free_gold_resources(void);

#endif // GOLD_SYSTEM_H
