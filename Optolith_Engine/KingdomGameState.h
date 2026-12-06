
// KingdomGameState.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "GameStateManager.h"
#include "kingdom_game.h"
#include <stdbool.h>
#include "OpenGL_texture.h"

#define MAX_BANNERS 8

typedef struct SpriteSheet SpriteSheet;

typedef enum {
    VOICE_DEFAULT,
    VOICE_MALE,
    VOICE_FEMALE,
    VOICE_OLD,
    VOICE_YOUNG,
    VOICE_ROBOT,
    VOICE_MONSTER
} VoiceProfile;

typedef enum {
    KD_DIR_DOWN = 0,
    KD_DIR_LEFT,
    KD_DIR_RIGHT
    //KD_DIR_UP // unused
} KingdomDir;

typedef struct {
    int npc_id;
    float x, y;      // screen position
    float anim_t;    // 0..1 entrance/exit animation

    VoiceProfile voice;

    // simple animation/orientation
    KingdomDir dir;
    int baseSpriteIndices[4];   // DOWN, LEFT, RIGHT, (UP unused)
    int current_frame;          // 0 or 1
    Uint32 last_frame_time;
    Uint32 frameDuration;       // e.g. 250 ms
} KingdomNPCVisual;

typedef enum {
    KD_TURN_NONE,
    KD_TURN_LEFT_TO_DOWN,
    KD_TURN_DOWN_TO_RIGHT,
    KD_TURN_DONE
} KingdomTurnState;

typedef struct {
    bool active;
    int selected;    // 0 = YES, 1 = NO
} KingdomYesNoMenu;

typedef enum {
    FLOW_INTRO_START,
    FLOW_NPC_APPROACH,
    FLOW_NPC_IDLE,
    FLOW_DIALOG_STREAM,
    FLOW_WAIT_FOR_INPUT,
    FLOW_REACTION_DELAY,
    FLOW_FOLLOWUP_DIALOG,
    FLOW_APPLY_EFFECTS,
    FLOW_NPC_EXIT,
    FLOW_SAVE_BANNER,
    FLOW_SHORT_PAUSE,
    FLOW_DAILY_REPORT,
    FLOW_DAY_TRANSITION
} KingdomFlowState;

// ICONs
typedef enum {
    ICON_POPULATION = 114,
    ICON_HAPPINESS  = 115,
    ICON_GOLD       = 116,
} IconID;

typedef struct {
    char text[64];
    int x, y;
    int frameCount;
    SDL_Color color;
    bool screen_space;

    bool has_icon;
    IconID icon;
    int icon_offset_x; // relative to text
    int icon_offset_y;
} FloatingText;

typedef struct {
    GameStateInterface base;

    KingdomState state;      // core kingdom state

    GLTexture bg_texture;    // Throne Room background

    // StoneSlab + Scrolls
    float report_slide;     // 0..1 slide animation
    float scroll_top_slide;
    float scroll_bottom_slide;
    float report_text_timer;
    float report_text_alpha[8];   // enough for all lines
    bool sfx_line_played[7];
    bool sfx_slab_done;
    bool sfx_scroll_top_done;
    bool sfx_scroll_bottom_done;
    bool report_despawn;

    KingdomNPCVisual npc_vis;
    SpriteSheet* hero_sprite; // main_game hero = King/Queen

    // hero anim/orientation
    KingdomDir hero_dir;
    int hero_baseSpriteIndices[4];
    int hero_current_frame;
    Uint32 hero_last_frame_time;
    Uint32 hero_frameDuration;
    // Turn animation
    KingdomTurnState npc_turn_state;
    float npc_turn_timer;
    int hero_frameToDraw;
    int npc_frameToDraw;

    // for floating text
    float hero_x;
    float hero_y;

    KingdomYesNoMenu menu;

    bool dialog_active;
    const char* dialog_text;
    bool followup_pending;

    bool report_active;
    const char* report_text;

    KingdomFlowState flow;
    float flow_timer;
    float text_progress; // for typewriter

    // 🔊 Voice
    float blip_timer;      // time since last blip
    float blip_interval;   // minimum delay between blips

    // Buff/Debuff banners
    char banner_text[MAX_BANNERS][128];
    int banner_count;
    int banner_index;
    float banner_alpha;   // fade animation
    float banner_timer;   // hold timer

    // HUD flash timers per resource
    float res_flash[RES__COUNT];

    bool special_music_active; // Life Deleter theme

    float visual_hours;   // for smooth DAY&NIGHT cycle

} KingdomGameWrapper;

GameStateInterface* create_kingdom_game_state(void);

// accessor if you need the core from outside
KingdomState* kingdom_state_get_game(GameStateInterface* state);
bool kingdom_game_finished(GameStateInterface* state);
