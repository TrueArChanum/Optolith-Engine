
//  KingdomGameState.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "KingdomGameState.h"
#include "asset_manager.h"
#include "camera.h"
#include "game_init.h"
#include "kingdom_game.h"
#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "SDL_colors.h"
#include "config.h"
#include <stdlib.h>
#include <string.h>
#include "sprite_draw.h"

#include "frame_time.h"

// UNITS/HUD POSITIONING
#define HERO_FLOAT_X   20
#define HERO_FLOAT_Y   (WINDOW_HEIGHT - 32)

#define NPC_FLOAT_X    (WINDOW_WIDTH - 140)
#define NPC_FLOAT_Y    (WINDOW_HEIGHT - 32)

#define POP_HUD_X      110
#define POP_HUD_Y      0

// YES/NO MENU POSITIONING
#define YESNO_CENTER_X      ((WINDOW_WIDTH / 2)   - 15)
#define YESNO_CENTER_Y      ((WINDOW_HEIGHT - 40) - 20)

#define YESNO_BUTTON_W      24
#define YESNO_BUTTON_H      24

// Offsets relative to center
static const int YESNO_OFFSET_X[2] = { -24, 24 };
static const int YESNO_OFFSET_Y[2] = { 0, 0 };

typedef struct {
    int frame1;
    int frame2;
    int text_frame;
} KingdomMenuSpriteInfo;

// YES/NO sprites: same indices as main_game
static KingdomMenuSpriteInfo kingdom_yesno_sprites[] = {
    {0, 1, 0},  // YES: frame0, frame1, text0
    {2, 3, 1}   // NO:  frame2, frame3, text1
};

typedef enum {
    x_pop  = 12,
    x_hap  = 12,
    x_gold = 12,
    y_pop  = 10,
    y_hap  = 20,
    y_gold = 30,
} ResourcesPositions;

typedef enum {
    HERO_VOICE_MALE,
    HERO_VOICE_FEMALE,
    HERO_VOICE_ROBOT
} HeroVoiceType; // YES/NO

enum {  MAX_FLOATING_TEXTS  =   8  };
static FloatingText floatingTexts[MAX_FLOATING_TEXTS];
static int numFloatingTexts = 0;

enum {
    KINGDOM_MAX_DIALOG_LINES       = 3,
    KINGDOM_MAX_DIALOG_TEXT_LENGTH = 128
};

typedef struct {
    char lines[KINGDOM_MAX_DIALOG_LINES][KINGDOM_MAX_DIALOG_TEXT_LENGTH];
    int current_line;
    int total_lines;
    bool active;
} KingdomDialogBox;

typedef struct {
    float chars_per_sec;   // typewriter speed
    float blip_interval;   // minimum time between blips
    float volume_scale;    // base volume multiplier
    float vowel_only;      // 1 = only vowels trigger blips
} VoiceParams;

static VoiceParams voice_params[] = {
    [VOICE_DEFAULT] = { 15.0f, 0.015f, 1.0f, 0.0f },
    [VOICE_MALE]    = { 14.0f, 0.020f, 1.2f, 0.0f },
    [VOICE_FEMALE]  = { 16.0f, 0.013f, 0.9f, 0.0f },
    [VOICE_OLD]     = { 12.0f, 0.030f, 0.7f, 1.0f },
    [VOICE_YOUNG]   = { 18.0f, 0.010f, 1.1f, 0.0f },
    [VOICE_ROBOT]   = { 20.0f, 0.008f, 1.3f, 0.0f },
    [VOICE_MONSTER] = { 10.0f, 0.040f, 1.5f, 1.0f }
};

// helpers for backgrounds in kingdom.png
typedef struct {
    float u0, v0, u1, v1;
} UVRect;
// Sector:
// 0 1
// 2 3
static UVRect atlas_sector_uv(int sector) {
    int sx = (sector % 2) * 320;
    int sy = (sector / 2) * 224;

    float u0 = sx / 640.0f;
    float v0 = sy / 448.0f;
    float u1 = (sx + 320) / 640.0f;
    float v1 = (sy + 224) / 448.0f;

    return (UVRect){u0, v0, u1, v1};
}
// helpers for sub‑regions inside sector 0;
// sub‑regions:
// a b
//   c
static UVRect atlas_subregion_uv(int x, int y, int w, int h) {
    float u0 = x / 640.0f;
    float v0 = y / 448.0f;
    float u1 = (x + w) / 640.0f;
    float v1 = (y + h) / 448.0f;
    return (UVRect){u0, v0, u1, v1};
}

// Forward declarations (rendering + helpers)
static void kingdom_render_gl(const KingdomState* state, KingdomGameWrapper* w);
static void kingdom_draw_dialog_box(const KingdomGameWrapper* w);
//static void kingdom_draw_report_box(const char* text);
static void kingdom_draw_report_box(const KingdomGameWrapper* w);
static void kingdom_draw_resources(const KingdomState* state, const float flash[RES__COUNT]);
static void flash_resource(KingdomGameWrapper* w, KingdomResource res);
//static void spawn_screen_floating_text(int x, int y, const char* msg, SDL_Color color);
static void spawn_resource_floating_text(int x, int y, const char* msg, SDL_Color color, IconID icon);

static void update_idle_anim(Uint32 now,
                             int baseIndices[4],
                             KingdomDir dir,
                             Uint32* last_time,
                             Uint32* frameDuration,
                             int* current_frame,
                             int* out_frameToDraw);
// flow helpers
static void start_short_pause(KingdomGameWrapper* w, float min_s, float max_s);
static void start_npc_approach(KingdomGameWrapper* w);
static void start_dialog_stream(KingdomGameWrapper* w);
static void start_wait_for_input(KingdomGameWrapper* w);
static void start_reaction_delay(KingdomGameWrapper* w);
static void start_apply_effects(KingdomGameWrapper* w);
static void start_npc_exit(KingdomGameWrapper* w);
static void start_daily_report(KingdomGameWrapper* w);
static void start_day_transition(KingdomGameWrapper* w);

// YES/NO

/*  // NOTE: NPC voice; not used...
static bool npc_is_female(int npc_id) {
    switch (npc_id) {
        case NPC_GRANDMA:
        case NPC_WITCH:
            return true;

        case NPC_THIEF:
        case NPC_LIFE_DELETER:
            return false;

        default:
            return false;
    }
}

static void play_yesno_reaction_sound(const KingdomGameWrapper* w, bool yes_choice) {
    bool female = npc_is_female(w->npc_vis.npc_id);

    if (yes_choice) {
        // YES reaction
        if (female) play_sound("npc_mumble_female");
        else        play_sound("npc_mumble_male");
    } else {
        // NO reaction
        if (female) play_sound("succubus_laugh");
        else        play_sound("crit");
    }
}
*/

// detect hero voice type
static HeroVoiceType get_hero_voice_type(const SpriteSheet* sheet) {

    if (!sheet)
        return HERO_VOICE_MALE; // fallback

    // Human
    if (sheet == hero_human_female_sheet) return HERO_VOICE_FEMALE;
    if (sheet == hero_human_male_sheet)   return HERO_VOICE_MALE;

    // Robot (all share same voice)
    if (sheet == hero_robot_binary_sheet)   return HERO_VOICE_ROBOT;
    if (sheet == hero_robot_ternary_sheet)  return HERO_VOICE_ROBOT;
    if (sheet == hero_robot_quantum_sheet)  return HERO_VOICE_ROBOT;

    // Mystic
    if (sheet == hero_mystic_primordial_sheet)  return HERO_VOICE_MALE;
    if (sheet == hero_mystic_undefined_sheet)   return HERO_VOICE_FEMALE;
    if (sheet == hero_mystic_transgender_sheet) return HERO_VOICE_FEMALE;

    return HERO_VOICE_MALE;
}

static void play_yesno_reaction_sound(const KingdomGameWrapper* w, bool yes_choice) {

    HeroVoiceType voice = get_hero_voice_type(w->hero_sprite);

    switch (voice) {

        case HERO_VOICE_FEMALE:
        if (yes_choice)
            play_sound("UwU_YES");
        else
            play_sound("Uh_Oh");
        break;

        case HERO_VOICE_MALE:
        if (yes_choice)
            play_sound("HmHm");
        else
            play_sound("nani");
        break;

        case HERO_VOICE_ROBOT:
        if (yes_choice)
            play_sound("Affirmative");
        else
            play_sound("Access_denied");
        break;
    }
}

static int kingdom_get_frame(KingdomMenuSpriteInfo info, bool is_selected) {
    if (!is_selected) return info.frame1;

    Uint32 ticks = g_frame_time.ticks;
    return (ticks / 200 % 2 == 0) ? info.frame1 : info.frame2;
}

static SDL_Rect yesno_get_rect(int index) {
    SDL_Rect r;
    r.x = YESNO_CENTER_X + YESNO_OFFSET_X[index];
    r.y = YESNO_CENTER_Y + YESNO_OFFSET_Y[index];
    r.w = YESNO_BUTTON_W;
    r.h = YESNO_BUTTON_H;
    return r;
}

static void yesno_handle_keyboard(KingdomGameWrapper* w, KingdomState* k, SDL_Keycode key) {

    int old_sel = w->menu.selected;
    int new_sel = old_sel;

    // Hover movement
    if (key == SDLK_LEFT || key == SDLK_a) {
        new_sel = 0;
    }
    else if (key == SDLK_RIGHT || key == SDLK_d) {
        new_sel = 1;
    }

    // 🔊 Hover sound when selection changes
    if (new_sel != old_sel) {
        w->menu.selected = new_sel;
        play_sound("open");
        return;
    }

    // Confirm actions
    if (key == SDLK_RETURN || key == SDLK_SPACE) {

        bool yes = (w->menu.selected == 0);

        play_sound("confirm");
        play_yesno_reaction_sound(w, yes);   // 🔊 reaction

        kingdom_choose(k, yes);
        w->menu.active = false;
        w->dialog_active = false;
        start_reaction_delay(w);
    }
    else if (key == SDLK_y) {

        play_sound("confirm");
        play_yesno_reaction_sound(w, true);

        kingdom_choose(k, true);
        w->menu.active = false;
        w->dialog_active = false;
        start_reaction_delay(w);
    }
    else if (key == SDLK_n) {

        play_sound("confirm");
        play_yesno_reaction_sound(w, false);

        kingdom_choose(k, false);
        w->menu.active = false;
        w->dialog_active = false;
        start_reaction_delay(w);
    }
}

static void yesno_handle_mousemotion(KingdomGameWrapper* w, int mx, int my) {
    SDL_Rect yes_r = yesno_get_rect(0);
    SDL_Rect no_r  = yesno_get_rect(1);

    int old_sel = w->menu.selected;
    int new_sel = old_sel;

    if (mx >= yes_r.x && mx <= yes_r.x + yes_r.w &&
        my >= yes_r.y && my <= yes_r.y + yes_r.h) {
        new_sel = 0;
        }
    else if (mx >= no_r.x && mx <= no_r.x + no_r.w &&
            my >= no_r.y && my <= no_r.y + no_r.h) {
            new_sel = 1;
            }

            if (new_sel != old_sel) {
                w->menu.selected = new_sel;
                play_sound("open");   // 🔊 hover sound
            }
}

static void yesno_handle_mouseclick(KingdomGameWrapper* w, KingdomState* k, int mx, int my) {
    SDL_Rect yes_r = yesno_get_rect(0);
    SDL_Rect no_r  = yesno_get_rect(1);

    if (mx >= yes_r.x && mx <= yes_r.x + yes_r.w &&
        my >= yes_r.y && my <= yes_r.y + yes_r.h) {

    play_sound("confirm");
    play_yesno_reaction_sound(w, true);   // 🔊 reaction YES

    kingdom_choose(k, true);
    w->menu.active = false;
    w->dialog_active = false;
    start_reaction_delay(w);
        }
    else if (mx >= no_r.x && mx <= no_r.x + no_r.w &&
            my >= no_r.y && my <= no_r.y + no_r.h) {

        play_sound("confirm");
        play_yesno_reaction_sound(w, false);  // 🔊 reaction NO

        kingdom_choose(k, false);
        w->menu.active = false;
        w->dialog_active = false;
        start_reaction_delay(w);
        }
}

// Accessors
KingdomState* kingdom_state_get_game(GameStateInterface* state) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)state;
    return &w->state;
}

bool kingdom_game_finished(GameStateInterface* state) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)state;
    return w->base.finished;
}

static bool kingdom_is_finished(GameStateInterface* self) {
    if (self->has_been_popped) return false;
    return self->finished;
}

// Event handling (state-aware)
static void handle_event(GameStateInterface* self, SDL_Event* e) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)self;
    KingdomState* k = &w->state;

    // GLOBAL ESC EXIT
    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_ESCAPE) {
        self->finished = true;
        return;
    }

    // BANNER (modal)
    if (w->flow == FLOW_SAVE_BANNER && w->banner_count > 0) {

        bool skip = false;

        if (e->type == SDL_KEYDOWN &&
            (e->key.keysym.sym == SDLK_RETURN ||
            e->key.keysym.sym == SDLK_SPACE)) {
            skip = true;
            }

            if (e->type == SDL_MOUSEBUTTONDOWN &&
                e->button.button == SDL_BUTTON_LEFT) {
                skip = true;
                }

                if (skip) {
                    w->banner_index++;

                    if (w->banner_index >= w->banner_count) {

                        // Floating text for pending modifier effects
                        char buf[64];

                        if (k->pending_pop_change != 0) {
                            snprintf(buf, sizeof(buf), "%+d Population", k->pending_pop_change);
                            spawn_resource_floating_text(POP_HUD_X + 0, POP_HUD_Y + 12, buf, COLOR_WHITE, ICON_POPULATION);
                            flash_resource(w, RES_POPULATION); // ⭐
                        }

                        if (k->pending_hap_change != 0) {
                            snprintf(buf, sizeof(buf), "%+d Happiness", k->pending_hap_change);
                            spawn_resource_floating_text(POP_HUD_X + 0, POP_HUD_Y + 24, buf, COLOR_GREEN, ICON_HAPPINESS);
                            flash_resource(w, RES_HAPPINESS); // ⭐
                        }

                        if (k->pending_gold_change != 0) {
                            snprintf(buf, sizeof(buf), "%+d Gold", k->pending_gold_change);
                            spawn_resource_floating_text(POP_HUD_X + 0, POP_HUD_Y + 36, buf, COLOR_GOLD, ICON_GOLD);
                            flash_resource(w, RES_GOLD); // ⭐
                        }

                        // Apply pending effects
                        k->population += k->pending_pop_change;
                        k->happiness  += k->pending_hap_change;
                        k->gold       += k->pending_gold_change;

                        // Clamp
                        if (k->population < 1)   k->population = 1;
                        if (k->population > 100) k->population = 100;
                        if (k->happiness < 0)    k->happiness = 0;
                        if (k->happiness > 500)  k->happiness = 500;

                        start_daily_report(w);
                    }
                    return;
                }

                return; // banner is modal
    }

    // DAILY REPORT (modal)
    if (w->flow == FLOW_DAILY_REPORT && w->report_active) {

        bool close = false;

        if (e->type == SDL_KEYDOWN &&
            (e->key.keysym.sym == SDLK_RETURN ||
            e->key.keysym.sym == SDLK_SPACE)) {
            close = true;
            }

            if (e->type == SDL_MOUSEBUTTONDOWN &&
                e->button.button == SDL_BUTTON_LEFT) {
                close = true;
                }

                if (close) {

                    w->report_despawn = true;

                    // Floating text for natural population change
                    if (k->natural_pop_change != 0) {
                        char buf[64];
                        snprintf(buf, sizeof(buf), "%+d Population", k->natural_pop_change);
                        spawn_resource_floating_text(POP_HUD_X + 0, POP_HUD_Y + 12, buf, COLOR_WHITE, ICON_POPULATION);
                        flash_resource(w, RES_POPULATION); // ⭐
                    }

                    // Apply natural population change
                    if (k->natural_pop_change != 0) {
                        k->population += k->natural_pop_change;

                        if (k->population < 0)  k->population = 0;
                        if (k->population > 50) k->population = 50;
                    }
                    return;
                }
                return; // modal
    }

    // DIALOG STREAM (typewriter skip)
    if (w->flow == FLOW_DIALOG_STREAM && w->dialog_active && w->dialog_text) {

        bool skip = false;

        if (e->type == SDL_KEYDOWN &&
            (e->key.keysym.sym == SDLK_RETURN ||
            e->key.keysym.sym == SDLK_SPACE)) {
            skip = true;
            }

            if (e->type == SDL_MOUSEBUTTONDOWN &&
                e->button.button == SDL_BUTTON_LEFT) {
                skip = true;
                }

                if (skip) {
                    w->text_progress = (float)strlen(w->dialog_text);
                    return;
                }
    }

    // FOLLOW-UP DIALOG
    if (w->flow == FLOW_FOLLOWUP_DIALOG && w->dialog_active) {

        bool close = false;

        if (e->type == SDL_KEYDOWN &&
            (e->key.keysym.sym == SDLK_RETURN ||
            e->key.keysym.sym == SDLK_SPACE)) {
            close = true;
            }

            if (e->type == SDL_MOUSEBUTTONDOWN &&
                e->button.button == SDL_BUTTON_LEFT) {
                close = true;
                }

                if (close) {
                    start_wait_for_input(w);
                    return;
                }

                return; // modal
    }

    // YES/NO CHOICE HANDLING
    if (w->flow == FLOW_WAIT_FOR_INPUT && w->menu.active) {

        switch (e->type) {

            case SDL_KEYDOWN:
                yesno_handle_keyboard(w, k, e->key.keysym.sym);
                return;

            case SDL_MOUSEMOTION:
                yesno_handle_mousemotion(w,
                                         e->motion.x / SCALE,
                                         e->motion.y / SCALE);
                return;

            case SDL_MOUSEBUTTONDOWN:
                if (e->button.button == SDL_BUTTON_LEFT) {
                    yesno_handle_mouseclick(w, k,
                                            e->button.x / SCALE,
                                            e->button.y / SCALE);
                }
                return;
        }
    }
}

// Flow helpers
static float frand_range(float a, float b) {
    float t = (float)rand() / (float)RAND_MAX;
    return a + (b - a) * t;
}

static void start_short_pause(KingdomGameWrapper* w, float min_s, float max_s) {
    w->flow = FLOW_SHORT_PAUSE;
    w->flow_timer = frand_range(min_s, max_s);
}

static VoiceProfile npc_voice_for(int npc_id) {
    switch (npc_id) {
        case NPC_GRANDMA:           return VOICE_OLD;
        case NPC_WITCH:             return VOICE_FEMALE;
        case NPC_THIEF:             return VOICE_YOUNG;
        case NPC_LIFE_DELETER:      return VOICE_ROBOT;
        default:                    return VOICE_DEFAULT;
    }
}

static void play_dialog_blip(VoiceProfile voice) {
    // Base volume
    int volume = MIX_MAX_VOLUME / 2;

    // Random volume wobble (±20%)
    float vol_factor = 0.8f + (rand() % 40) / 100.0f; // 0.8–1.2
    volume = (int)(volume * vol_factor);

    // Stereo wobble
    Uint8 left = 255, right = 255;
    int pan = rand() % 60 - 30; // -30..+30
    if (pan > 0) right -= pan;
    else left += pan;

    // Voice-based adjustments
    switch (voice) {
        case VOICE_MALE:
            volume *= 0.9f;
            break;
        case VOICE_FEMALE:
            volume *= 0.7f;
            break;
        case VOICE_OLD:
            volume *= 0.6f;
            break;
        case VOICE_YOUNG:
            volume *= 1.1f;
            break;
        case VOICE_ROBOT:
            volume *= 1.2f;
            break;
        case VOICE_MONSTER:
            volume *= 1.3f;
            break;
        default:
            break;
    }

    // Clamp volume
    if (volume > MIX_MAX_VOLUME) volume = MIX_MAX_VOLUME;
    if (volume < 0) volume = 0;

    play_sound_with_volume_and_pan("speak", volume, left, right);
}

static void start_npc_approach(KingdomGameWrapper* w) {
    w->flow = FLOW_NPC_APPROACH;
    w->flow_timer = 0.0f;
    w->npc_vis.anim_t = 0.0f;
    // 🎤 Assign voice based on NPC
    w->npc_vis.voice = npc_voice_for(w->npc_vis.npc_id);

    w->hero_dir = KD_DIR_RIGHT; // hero looks toward NPC on the right
    w->npc_vis.dir = KD_DIR_LEFT;   // appears facing left
    w->npc_turn_state = KD_TURN_NONE;

}

static void start_npc_idle(KingdomGameWrapper* w) {
    w->flow = FLOW_NPC_IDLE;
    w->flow_timer = frand_range(0.2f, 0.4f); // 200–400 ms
}

static void start_dialog_stream(KingdomGameWrapper* w) {
    w->flow = FLOW_DIALOG_STREAM;
    w->dialog_active = true;
    w->text_progress = 0.0f;
}

static void start_wait_for_input(KingdomGameWrapper* w) {
    w->flow = FLOW_WAIT_FOR_INPUT;
    w->menu.active = true;
    w->menu.selected = 0;

    // ⭐ This is the correct place
    w->state.awaiting_choice = true;
}

static void start_reaction_delay(KingdomGameWrapper* w) {
    w->flow = FLOW_REACTION_DELAY;
    w->flow_timer = frand_range(0.25f, 0.75f); // 250–750 ms

    w->npc_turn_state = KD_TURN_LEFT_TO_DOWN;
    w->npc_turn_timer = 0.222f; // 222 ms
}

static void start_apply_effects(KingdomGameWrapper* w) {
    w->flow = FLOW_APPLY_EFFECTS;
    w->flow_timer = 0.6f; // time for the popups to live before NPC exit

    KingdomState* k = &w->state;

    int d_pop  = k->last_delta[RES_POPULATION];
    int d_hap  = k->last_delta[RES_HAPPINESS];
    int d_gold = k->last_delta[RES_GOLD];

    char buf[64];

    printf("APPLY EFFECTS: pop=%d hap=%d gold=%d\n", d_pop, d_hap, d_gold);

    // POPULATION near top-right HUD
    if (d_pop != 0) {
        snprintf(buf, sizeof(buf), "%+d Population", d_pop);

        spawn_resource_floating_text(POP_HUD_X + 0,
                                     POP_HUD_Y + 12,
                                     buf,
                                     COLOR_TEXT, ICON_POPULATION);
        flash_resource(w, RES_POPULATION);
    }

    // HAPPINESS over NPC
    if (d_hap != 0) {
        snprintf(buf, sizeof(buf), "%+d Happiness", d_hap);

        int npc_x = NPC_FLOAT_X;
        int npc_y = NPC_FLOAT_Y;

        // if you already store NPC screen pos in npc_vis.x/y, use that:
        //if (w->npc_vis.x != 0.0f || w->npc_vis.y != 0.0f) {
        if (!float_zero(w->npc_vis.x) || !float_zero(w->npc_vis.y)) {

            npc_x = (int)w->npc_vis.x;
            npc_y = (int)w->npc_vis.y;
        }

        spawn_resource_floating_text(npc_x,
                                   npc_y - 24,
                                   buf,
                                   COLOR_GREEN, ICON_HAPPINESS);
        flash_resource(w, RES_HAPPINESS);
    }

    // GOLD over Hero
    if (d_gold != 0) {
        snprintf(buf, sizeof(buf), "%+d Gold", d_gold);

        spawn_resource_floating_text(HERO_FLOAT_X,
                                     HERO_FLOAT_Y - 24,
                                     buf,
                                     COLOR_GOLD, ICON_GOLD);
        flash_resource(w, RES_GOLD);
    }
}

static void start_npc_exit(KingdomGameWrapper* w) {

    w->flow = FLOW_NPC_EXIT;
    w->flow_timer = 0.0f;

    // NPC exits from anim_t = 1 → 0
    w->npc_vis.anim_t = 1.0f;
    w->npc_vis.dir = KD_DIR_RIGHT; // leave facing right

    // Hero returns to idle facing down
    w->hero_dir = KD_DIR_DOWN;
}

static void queue_banner(KingdomGameWrapper* w, const char* text) {
    if (w->banner_count >= MAX_BANNERS) return;
    snprintf(w->banner_text[w->banner_count], 128, "%s", text);
    w->banner_count++;
}

static void kingdom_queue_modifiers_banners(KingdomGameWrapper* w) {
    KingdomState* k = &w->state;

    printf("[BANNERS] day=%d circus=%d haunting=%d fest=%d life_deleter=%d\n",
           k->day,
           k->mods.circus_active,
           k->mods.haunting_active,
           k->mods.festival_today,
           k->mods.life_deleter_threat);

    if (k->mods.circus_active)
        queue_banner(w, "The circus is in town!");

    if (k->mods.haunting_active)
        queue_banner(w, "Evil spirits haunt the city...");

    if (k->mods.festival_today)
        queue_banner(w, "A festival was held! ");

    if (k->mods.life_deleter_threat)
        queue_banner(w, "The Life Deleter threatens the kingdom!");

    printf("[BANNERS] banner_count=%d\n", w->banner_count);
}

static void start_daily_report(KingdomGameWrapper* w) {
    KingdomState* k = &w->state;

    // Reset fade-in system
    w->report_text_timer = 0.0f;
    for (int i = 0; i < 7; ++i)
        w->sfx_line_played[i] = false;

    w->sfx_slab_done = false;
    w->sfx_scroll_top_done = false;
    w->sfx_scroll_bottom_done = false;
    w->report_despawn = false;

    for (int i = 0; i < 8; ++i)
        w->report_text_alpha[i] = 0.0f;

    // Activate report
    if (k->pending_daily_report) {
        w->report_text = k->pending_daily_report;
        w->report_active = true;
        k->pending_daily_report = NULL;
    }

    // Flow setup
    w->flow = FLOW_DAILY_REPORT;
    w->flow_timer = 0.0f;

    // Slab + scroll animations
    w->report_slide = 0.0f;
    w->scroll_top_slide = 0.0f;
    w->scroll_bottom_slide = 0.0f;

}

static void start_day_transition(KingdomGameWrapper* w) {
    w->flow = FLOW_DAY_TRANSITION;
    w->flow_timer = frand_range(1.0f, 2.0f); // 1–2 sec
}

static void start_banner_display(KingdomGameWrapper* w) {
    w->flow = FLOW_SAVE_BANNER;
    w->banner_index = 0;
    w->banner_alpha = 0.0f;
    w->banner_timer = 0.0f;
}

// Flow update functions
static void update_short_pause(KingdomGameWrapper* w, float dt) {
    KingdomState* k = &w->state;

    // countdown
    if (w->flow_timer > 0.0f) {
        w->flow_timer -= dt;
        if (w->flow_timer > 0.0f)
            return;
    }

    // FIRST: if the day just ended, handle banners/report
    if (k->day_just_ended) {

        // Reset banners for the new night cycle
        w->banner_count = 0;

        // Queue banners
        kingdom_queue_modifiers_banners(w);

        // Clear the flag
        k->day_just_ended = false;

        if (w->banner_count > 0) {
            start_banner_display(w);
        } else {
            start_daily_report(w);
        }
        return;
    }

    // THEN: advance core logic (pick next event)
    kingdom_update(k, dt);

    // new event?
    if (k->current_event && !w->dialog_active) {

        const Event* ev = kingdom_get_current_event(k);

        w->dialog_text = ev ? ev->text : "";
        w->npc_vis.npc_id = ev ? ev->npc_id : NPC_NONE;
        w->npc_vis.anim_t = 0.0f;

        // prepare follow-up
        w->followup_pending = (ev && ev->followup_text != NULL);

        // not yet at YES/NO
        k->awaiting_choice = false;

        // ⭐ MUSIC SWITCH
        if (ev && ev->npc_id == NPC_LIFE_DELETER && !w->special_music_active) {
            play_music_endless("antares");
            w->special_music_active = true;
        }

        start_npc_approach(w);   // this will set w->flow = FLOW_NPC_APPROACH
        return;
    }
    // no event yet → wait a bit more
    start_short_pause(w, 0.1f, 0.5f);
}

static void update_npc_approach(KingdomGameWrapper* w, float dt) {
    // 1.0–1.5 sec entrance; use anim_t as 0..1
    float speed = 1.0f / frand_range(1.0f, 1.5f); // approximate
    w->npc_vis.anim_t += dt * speed;
    if (w->npc_vis.anim_t >= 1.0f) {
        w->npc_vis.anim_t = 1.0f;
        start_npc_idle(w);
    }
}

static void update_npc_idle(KingdomGameWrapper* w, float dt) {
    w->flow_timer -= dt;
    if (w->flow_timer <= 0.0f) {
        start_dialog_stream(w);
    }
}

static void update_dialog_stream(KingdomGameWrapper* w, float dt) {
    if (!w->dialog_text) return;

    VoiceParams vp = voice_params[w->npc_vis.voice];

    // If we are in a dramatic pause, count it down
    if (w->flow_timer > 0.0f) {
        w->flow_timer -= dt;
        if (w->flow_timer > 0.0f)
            return; // still pausing
            // pause finished → continue normally
    }

    // Typewriter speed
    w->text_progress += vp.chars_per_sec * dt;

    // Blip timing
    w->blip_timer += dt;

    int visible = (int)w->text_progress;
    static int last_visible = 0;

    // New character appeared?
    if (visible > last_visible) {

        char c = w->dialog_text[last_visible];

        // 🎭 DRAMATIC PAUSE: detect "..."
        if (last_visible >= 2) {
            if (w->dialog_text[last_visible - 2] == '.' &&
                w->dialog_text[last_visible - 1] == '.' &&
                w->dialog_text[last_visible]     == '.') {

                // Freeze typewriter for ~350 ms
                w->flow_timer = 0.35f;

            // Stop progress exactly at the third dot
            w->text_progress = (float)(last_visible + 1);

            last_visible = visible;
            return;
                }
        }

        // 🐢 SMALL PAUSE AFTER COMMAS
        if (c == ',' || c == ';') {
            w->flow_timer = 0.12f; // 120 ms pause
            w->text_progress = (float)(last_visible + 1);
            last_visible = visible;
            return;
        }

        // 🔊 BLIP SOUND LOGIC
        bool is_vowel = strchr("aeiouAEIOU", c) != NULL;

        bool should_blip =
        float_zero(vp.vowel_only) ||                     // all characters
        (float_equal(vp.vowel_only, 1.0f) && is_vowel);  // vowel-only voices

        /*
        bool should_blip =
        (vp.vowel_only == 0.0f) ||   // all characters
        (vp.vowel_only == 1.0f && is_vowel); // vowel-only voices */

        if (should_blip && w->blip_timer >= vp.blip_interval) {
            play_dialog_blip(w->npc_vis.voice);
            w->blip_timer = 0.0f;
        }

        last_visible = visible;
    }

    // END OF TEXT
    size_t len = strlen(w->dialog_text);
    if (w->text_progress >= (float)len) {
        w->text_progress = (float)len;
        last_visible = 0; // reset for next dialog

        KingdomState* k = &w->state;

        // ⭐ If we still have a follow-up line, show it now
        if (w->followup_pending) {
            const Event* ev = kingdom_get_current_event(k);
            if (ev && ev->followup_text) {
                w->dialog_text = ev->followup_text;
                w->text_progress = 0.0f;
                w->followup_pending = false;

                // stay in FLOW_DIALOG_STREAM
                return;
            }
            // safety: if something went wrong, just fall through to YES/NO
            w->followup_pending = false;
        }
        // No follow-up → go to YES/NO
        start_wait_for_input(w);
    }
}

static void update_reaction_delay(KingdomGameWrapper* w, float dt) {

    // 1. Count down reaction delay
    w->flow_timer -= dt;
    if (w->flow_timer <= 0.0f) {
        // After the delay, ALWAYS apply effects first
        start_apply_effects(w);
        return; // prevent NPC exit from firing in same frame
    }

    // 2. NPC turning animation (visual only)
    if (w->npc_turn_state != KD_TURN_NONE &&
        w->npc_turn_state != KD_TURN_DONE)
    {
        w->npc_turn_timer -= dt;
        if (w->npc_turn_timer <= 0.0f) {

            switch (w->npc_turn_state) {

                case KD_TURN_LEFT_TO_DOWN:
                    w->npc_vis.dir = KD_DIR_DOWN;
                    w->npc_turn_state = KD_TURN_DOWN_TO_RIGHT;
                    w->npc_turn_timer = 0.222f;
                    break;

                case KD_TURN_DOWN_TO_RIGHT:
                    w->npc_vis.dir = KD_DIR_RIGHT;
                    w->npc_turn_state = KD_TURN_DONE;
                    // ❌ DO NOT start exit here anymore
                    break;

                default:
                    break;
            }
        }
    }
}

static void update_effects(KingdomGameWrapper* w, float dt) {

    w->flow_timer -= dt;

    // When effect popups finish, start NPC exit
    if (w->flow_timer <= 0.0f) {
        start_npc_exit(w);
    }
}

static void update_npc_exit(KingdomGameWrapper* w, float dt) {
    float speed = 1.0f / 1.2f; // fixed speed for consistency
    w->npc_vis.anim_t -= dt * speed;

    if (w->npc_vis.anim_t <= 0.0f) {
        w->npc_vis.anim_t = 0.0f;
        w->npc_vis.npc_id = NPC_NONE;

        // ⭐ Resume normal music AFTER the NPC is fully gone
        if (w->special_music_active) {
            play_music_endless("space");
            w->special_music_active = false;
        }

        start_short_pause(w, 0.1f, 1.0f);
    }
}

static void update_day_transition(KingdomGameWrapper* w, float dt) {
    w->flow_timer -= dt;
    if (w->flow_timer <= 0.0f) {
        // after day transition, go back to short pause → next NPC
        start_short_pause(w, 0.1f, 1.0f);
    }
}

static void update_banner_display(KingdomGameWrapper* w, float dt) {
    // Fade in
    if (w->banner_alpha < 1.0f) {
        w->banner_alpha += dt * 2.0f; // fade speed
        if (w->banner_alpha > 1.0f)
            w->banner_alpha = 1.0f;
        return;
    }

    // Hold for 2 seconds
    w->banner_timer += dt;
    if (w->banner_timer < 2.0f)
        return;

    // Fade out
    w->banner_alpha -= dt * 2.0f;
    if (w->banner_alpha > 0.0f)
        return;

    printf("BANNER FLOW: alpha=%.2f index=%d/%d\n", (double)w->banner_alpha, w->banner_index, w->banner_count);

    // Move to next banner
    w->banner_index++;
    w->banner_timer = 0.0f;

    if (w->banner_index < w->banner_count) {
        // Reset alpha for next banner
        w->banner_alpha = 0.0f;
        return;
    }

    // All banners done → go to daily report
    start_daily_report(w);
}

// Main update (flow dispatcher)
static void update(GameStateInterface* self, Uint32 delta_ms) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)self;
    float dt = delta_ms / 1000.0f;

    // Animations
    Uint32 now = g_frame_time.ticks;

    // HERO
    int hero_frameToDraw = 0;
    update_idle_anim(now,
                     w->hero_baseSpriteIndices,
                     w->hero_dir,
                     &w->hero_last_frame_time,
                     &w->hero_frameDuration,
                     &w->hero_current_frame,
                     &hero_frameToDraw);

    w->hero_frameToDraw = hero_frameToDraw;

    // NPC (only when present)
    int npc_frameToDraw = 0;
    if (w->npc_vis.npc_id != NPC_NONE) {
        update_idle_anim(now,
                         w->npc_vis.baseSpriteIndices,
                         w->npc_vis.dir,
                         &w->npc_vis.last_frame_time,
                         &w->npc_vis.frameDuration,
                         &w->npc_vis.current_frame,
                         &npc_frameToDraw);
    }
    w->npc_frameToDraw  = npc_frameToDraw;

    // decay flash timers
    for (int i = 0; i < RES__COUNT; ++i) {
        if (w->res_flash[i] > 0.0f) {
            w->res_flash[i] -= dt;
            if (w->res_flash[i] < 0.0f) w->res_flash[i] = 0.0f;
        }
    }

    // Smooth visual DAY&NIGHT time
    {
        float target = w->state.hours;
        float current = w->visual_hours;

        // Handle wrap-around (23 → 0)
        float diff = target - current;
        if (diff > 12.0f)  diff -= 24.0f;
        if (diff < -12.0f) diff += 24.0f;

        // Speed: how fast visual time catches up (hours per second)
        const float catchup_speed = 0.5f;  // tweak: 0.5 = very slow, cinematic, 2.0 = snappy

        w->visual_hours += diff * dt * catchup_speed;

        // Keep in 0–24 range
        if (w->visual_hours < 0.0f)  w->visual_hours += 24.0f;
        if (w->visual_hours >= 24.0f) w->visual_hours -= 24.0f;
    }

    switch (w->flow) {

        case FLOW_INTRO_START:
            // you can add an intro advisor sequence here later
            start_short_pause(w, 0.1f, 0.3f);
            break;

        case FLOW_NPC_APPROACH:
            update_npc_approach(w, dt);
            break;

        case FLOW_NPC_IDLE:
            update_npc_idle(w, dt);
            break;

        case FLOW_DIALOG_STREAM:
            update_dialog_stream(w, dt);
            break;

        case FLOW_WAIT_FOR_INPUT:
            // input handled in handle_event
            break;

        case FLOW_REACTION_DELAY:
            update_reaction_delay(w, dt);
            break;

        case FLOW_FOLLOWUP_DIALOG:
            // currently handled via input; you can add timed follow-up here
            break;

        case FLOW_APPLY_EFFECTS:
            update_effects(w, dt);
            break;

        case FLOW_NPC_EXIT:
            update_npc_exit(w, dt);
            break;

        case FLOW_SAVE_BANNER:
            update_banner_display(w, dt);
            break;

        case FLOW_SHORT_PAUSE:
            update_short_pause(w, dt);
            break;

        case FLOW_DAILY_REPORT: {
            // NOTE: check out handle_event() too!
            // PHASE 1: SPAWN
            if (!w->report_despawn) {
                // slab animation
                w->report_slide += dt * 0.9f;
                if (w->report_slide > 1.0f)
                    w->report_slide = 1.0f;
                // play slab "socket" sound once
                if (!w->sfx_slab_done && w->report_slide >= 1.0f) {
                    play_sound("error");
                    w->sfx_slab_done = true;
                }

                // scroll top
                if (w->report_slide > 0.3f) {
                    w->scroll_top_slide += dt * 0.9f;
                    if (w->scroll_top_slide > 1.0f)
                        w->scroll_top_slide = 1.0f;
                }
                // play sound once when top scroll locks
                if (!w->sfx_scroll_top_done && w->scroll_top_slide >= 1.0f) {
                    play_sound("error");
                    w->sfx_scroll_top_done = true;
                }

                // scroll bottom
                if (w->report_slide > 0.6f) {
                    w->scroll_bottom_slide += dt * 0.9f;
                    if (w->scroll_bottom_slide > 1.0f)
                        w->scroll_bottom_slide = 1.0f;
                }
                // play sound once when bottom scroll locks
                if (!w->sfx_scroll_bottom_done && w->scroll_bottom_slide >= 1.0f) {
                    play_sound("error");
                    w->sfx_scroll_bottom_done = true;
                }

                // TEXT FADE-IN ONLY AFTER SLAB IS IN PLACE
                if (w->report_slide >= 1.0f) {

                    w->report_text_timer += dt;

                    const float delays[] = {
                        0.333f, // Day line
                        1.000f, // Population
                        1.250f, // Happiness
                        1.500f, // Gold
                        2.000f, // Mood
                        2.250f, // Trend line 1
                        2.500f  // Trend line 2
                    };

                    const char* sfx[] = {
                        "error",          // Day line
                        "fangs_bite",     // Population
                        "confirm",        // Happiness
                        "coin",           // Gold
                        "error",          // Mood
                        "error",          // Trend line 1
                        "error"           // Trend line 2
                    };

                    for (int i = 0; i < 7; ++i) {

                        // trigger sound once when fade-in starts
                        if (!w->sfx_line_played[i] &&
                            w->report_text_timer > delays[i]) {

                            play_sound(sfx[i]);
                        w->sfx_line_played[i] = true;
                            }

                            // fade alpha
                            if (w->report_text_timer > delays[i]) {
                                w->report_text_alpha[i] += dt * 3.0f;
                                if (w->report_text_alpha[i] > 1.0f)
                                    w->report_text_alpha[i] = 1.0f;
                            }
                      }
                }
                break;
            }
            // PHASE 2: DESPAWN (reverse animation)
            // fade text out
            for (int i = 0; i < 7; ++i) {
                w->report_text_alpha[i] -= dt * 3.0f;
                if (w->report_text_alpha[i] < 0.0f)
                    w->report_text_alpha[i] = 0.0f;
            }

            // scrolls slide out first
            w->scroll_top_slide -= dt * 1.2f;
            w->scroll_bottom_slide -= dt * 1.2f;

            if (w->scroll_top_slide < 0.0f)  w->scroll_top_slide = 0.0f;
            if (w->scroll_bottom_slide < 0.0f) w->scroll_bottom_slide = 0.0f;

            // slab slides out last
            if (float_zero(w->scroll_bottom_slide)) {
                w->report_slide -= dt * 1.2f;
                if (w->report_slide < 0.0f)
                    w->report_slide = 0.0f;
            }

            // when everything is gone → exit flow
            if (float_zero(w->report_slide)) {
                w->report_active = false;
                start_day_transition(w);
            }

            /*
            // slab slides out last
            if (w->scroll_bottom_slide == 0.0f) {
                w->report_slide -= dt * 1.2f;
                if (w->report_slide < 0.0f)
                    w->report_slide = 0.0f;
            }

            // when everything is gone → exit flow
            if (w->report_slide == 0.0f) {
                w->report_active = false;
                start_day_transition(w);
            }*/

            break;
        }

        case FLOW_DAY_TRANSITION:
            update_day_transition(w, dt);
            break;
    }
}

// Render
static void render(GameStateInterface* self) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)self;

    gl_begin_frame();

    kingdom_render_gl(&w->state, w);

    gl_end_frame();
}

// Enter / Exit
static void kingdom_on_enter(GameStateInterface* self) {
    (void)self;
    play_music_endless("space");
}

static void kingdom_on_exit(GameStateInterface* self) {
    KingdomGameWrapper* w = (KingdomGameWrapper*)self;
    if (!w) return;

    SDL_PauseAudio(1);
    Mix_HaltMusic();
    Mix_HaltChannel(-1);

    if (w->bg_texture.id) {
        glDeleteTextures(1, &w->bg_texture.id);
        w->bg_texture.id = 0;
    }

    clear_text_cache();
    clear_text_batches();

    free(w);
}

// State creation
extern GameState* get_game_state(); // main game accessor

GameStateInterface* create_kingdom_game_state(void) {

    KingdomGameWrapper* w = malloc(sizeof(KingdomGameWrapper));
    memset(w, 0, sizeof(KingdomGameWrapper));

    // Base interface setup
    w->base.type = STATE_MAIN_GAME;
    w->base.update  = update;
    w->base.render  = render;
    w->base.handle_event = handle_event;
    w->base.on_enter = kingdom_on_enter;
    w->base.on_exit  = kingdom_on_exit;
    w->base.is_finished = kingdom_is_finished;
    w->base.finished = false;

    // Initialize core kingdom state
    kingdom_init(&w->state);

    // Load textures, sprites, etc.
    w->bg_texture = asset_load_texture("Assets/kingdom.png");

    GameState* main = get_game_state();
    w->hero_sprite = main->player_unit.sprite_sheet;

    // Dialog system
    w->dialog_active = false;
    w->dialog_text   = NULL;

    // YES/NO menu
    w->menu.active   = false;
    w->menu.selected = 0;

    // NPC visual
    w->npc_vis.npc_id = NPC_NONE;
    w->npc_vis.anim_t = 1.0f;

    // Daily report
    w->report_active = false;
    w->report_text   = NULL;

    // Flow
    w->flow = FLOW_INTRO_START;
    w->flow_timer = 0.0f;
    w->text_progress = 0.0f;

    // Voice
    w->blip_timer = 0.0f;
    w->blip_interval = 0.016f; // 16 ms between blips (≈ 60 blips/sec)

    // Buff/Debuff - Banner
    w->banner_count = 0;
    w->banner_index = 0;
    w->banner_alpha = 0.0f;
    w->banner_timer = 0.0f;

    w->special_music_active = false;

    // flashes after floating text
    for (int i = 0; i < RES__COUNT; ++i)
        w->res_flash[i] = 0.0f;

    // Animations
    w->hero_dir           = KD_DIR_DOWN;
    w->hero_current_frame = 0;
    w->hero_last_frame_time = g_frame_time.ticks;
    w->hero_frameDuration = 250;

    w->hero_baseSpriteIndices[KD_DIR_DOWN]  = 0;
    w->hero_baseSpriteIndices[KD_DIR_LEFT]  = 2;
    w->hero_baseSpriteIndices[KD_DIR_RIGHT] = 2; // mirrored left
    //w->hero_baseSpriteIndices[KD_DIR_UP]    = 4;  // UP = unused.

    // assuming same layout as main_game hero
    w->npc_vis.baseSpriteIndices[KD_DIR_DOWN]  = 0;
    w->npc_vis.baseSpriteIndices[KD_DIR_LEFT]  = 2;
    w->npc_vis.baseSpriteIndices[KD_DIR_RIGHT] = 2;
    //w->npc_vis.baseSpriteIndices[KD_DIR_UP]    = 4; // UP = unused.

    w->npc_vis.dir             = KD_DIR_LEFT; // appears facing left
    w->npc_vis.current_frame   = 0;
    w->npc_vis.last_frame_time = g_frame_time.ticks;
    w->npc_vis.frameDuration   = 250;
    // fill npc_vis.baseSpriteIndices when set npc_vis.npc_id

    w->npc_turn_state = KD_TURN_NONE; // for NPC turning animation
    w->npc_turn_timer = 0.0f;

    w->visual_hours = w->state.hours; // smooth DAY&NIGHT

    // StoneSlab + Scrolls
    w->report_slide = 0.0f;
    w->scroll_top_slide = 0.0f;
    w->scroll_bottom_slide = 0.0f;
    w->report_text_timer = 0.0f;
    for (int i = 0; i < 8; ++i) w->report_text_alpha[i] = 0.0f;

    return (GameStateInterface*)w;
}

static void update_idle_anim(Uint32 now,
                             int baseIndices[4],
                             KingdomDir dir,
                             Uint32* last_time,
                             Uint32* frameDuration,
                             int* current_frame,
                             int* out_frameToDraw) {

    if (now - *last_time >= *frameDuration) {
        *current_frame = (*current_frame + 1) % 2;
        *last_time = now;
    }
    *out_frameToDraw = baseIndices[dir] + *current_frame;
}

// Renderer stuff
static void atlas_get_uv(const SpriteSheet* sheet, int frame,
                  float* u0, float* v0, float* u1, float* v1) {

    if (!sheet || !sheet->is_from_atlas) {
        *u0 = *v0 = 0.0f;
        *u1 = *v1 = 1.0f;
        return;
    }

    int padding = 1;

    int unit_x = sheet->atlas_col * (TILE_SIZE * 6 + padding);
    int unit_y = sheet->atlas_row * (TILE_SIZE + padding);

    int src_x = unit_x + frame * TILE_SIZE;
    int src_y = unit_y;
    int src_w = TILE_SIZE;
    int src_h = TILE_SIZE;

    *u0 = src_x / (float)atlas_units_width;
    *v0 = src_y / (float)atlas_units_height;
    *u1 = (src_x + src_w) / (float)atlas_units_width;
    *v1 = (src_y + src_h) / (float)atlas_units_height;
}

// NPC sprite lookup
static SpriteSheet* get_npc_sprite(int npc_id) {
    switch (npc_id) {

        case NPC_GRANDMA:           return npc_grandma_sheet;
        case NPC_WITCH:             return npc_witch_sheet;
        case NPC_THIEF:             return npc_thief_sheet;
        case NPC_LIFE_DELETER:      return npc_life_deleter_sheet;
        // add more NPCs here
        default:                    return NULL;
    }
}

static void draw_hero(KingdomGameWrapper* w) {
    SpriteSheet* sheet = w->hero_sprite;
    if (!sheet) return;

    int frame = w->hero_baseSpriteIndices[w->hero_dir] + w->hero_current_frame;
    bool flip_h = (w->hero_dir == KD_DIR_RIGHT);

    float x = 40;
    float y = WINDOW_HEIGHT - 32;

    // ⭐ Store hero screen position for floating text
    w->hero_x = x;
    w->hero_y = y;

    float u0, v0, u1, v1;
    atlas_get_uv(sheet, frame, &u0, &v0, &u1, &v1);
    if (flip_h) { float t = u0; u0 = u1; u1 = t; }

    batch_add_quad_gl(&units_batch_gl,
                      x, y,
                      TILE_SIZE, TILE_SIZE,
                      u0, v0, u1, v1,
                      COLOR_WHITE);
}

static void draw_npc(KingdomGameWrapper* w, int npc_frameToDraw) {
    KingdomNPCVisual* v = &w->npc_vis;
    SpriteSheet* sheet = get_npc_sprite(v->npc_id);
    if (!sheet) return;

    float start_x = WINDOW_WIDTH + 40;
    float end_x   = WINDOW_WIDTH - 120;
    float x = start_x + (end_x - start_x) * v->anim_t;
    float y = WINDOW_HEIGHT - 32;

    // ⭐ Store NPC screen position for floating text
    v->x = x;
    v->y = y;

    bool flip_h = (v->dir == KD_DIR_RIGHT);

    float u0, v0, u1, v1;
    atlas_get_uv(sheet, npc_frameToDraw, &u0, &v0, &u1, &v1);
    if (flip_h) { float t = u0; u0 = u1; u1 = t; }

    batch_add_quad_gl(&units_batch_gl,
                      x, y,
                      TILE_SIZE, TILE_SIZE,
                      u0, v0, u1, v1,
                      COLOR_WHITE);
}

static inline void safe_strcpy_trunc(char *dst, size_t dst_size, const char *src) {
    if (dst_size == 0) return;

    size_t len = strlen(src);
    if (len >= dst_size)
        len = dst_size - 1;

    memcpy(dst, src, len);
    dst[len] = '\0';
}

static void kingdom_wrap_text(const char* src,
                              char out_lines[MAX_DIALOG_LINES][MAX_DIALOG_TEXT_LENGTH],
                              int max_width_px,
                              int* out_line_count) {

    char buffer[256];
    safe_strcpy_trunc(buffer, sizeof(buffer), src);

    char* token = strtok(buffer, " ");
    char line[256] = {0};
    int line_index = 0;

    while (token && line_index < MAX_DIALOG_LINES) {

        char test[256];

        size_t line_len = strlen(line);
        size_t tok_len  = strlen(token);

        if (line_len > sizeof(test) - 2)
            line_len = sizeof(test) - 2;

        if (tok_len > sizeof(test) - 2 - line_len)
            tok_len = sizeof(test) - 2 - line_len;

        memcpy(test, line, line_len);
        memcpy(test + line_len, token, tok_len);
        test[line_len + tok_len] = ' ';
        test[line_len + tok_len + 1] = '\0';

        int w = measure_text_width(test);

        if (w > max_width_px) {
            safe_strcpy_trunc(out_lines[line_index],
                              MAX_DIALOG_TEXT_LENGTH,
                              line);
            line_index++;

            line[0] = '\0';
            line_len = 0;
        }

        size_t cur_len = strlen(line);
        if (cur_len + tok_len + 2 < sizeof(line)) {
            memcpy(line + cur_len, token, tok_len);
            line[cur_len + tok_len] = ' ';
            line[cur_len + tok_len + 1] = '\0';
        }

        token = strtok(NULL, " ");
    }

    if (line_index < MAX_DIALOG_LINES) {
        safe_strcpy_trunc(out_lines[line_index],
                          MAX_DIALOG_TEXT_LENGTH,
                          line);
        line_index++;
    }

    *out_line_count = line_index;
}

static void substring_visible(const char* src, float visible_chars, char* out) {
    int len = (int)visible_chars;
    if (len < 0) len = 0;

    int src_len = strlen(src);
    if (len > src_len) len = src_len;

    strncpy(out, src, len);
    out[len] = '\0';
}

static void kingdom_draw_dialog_box(const KingdomGameWrapper* w) {
    const int x     = 16;
    const int y     = WINDOW_HEIGHT - 140;
    const int w_box = WINDOW_WIDTH - 32;
    const int h_box = 80;

    // 1. Background (rect batch) – just enqueue, no flush
    SDL_Color bg = (SDL_Color){0, 0, 128, 180};
    batch_add_quad_gl(&rect_batch_gl,
                      x + 2, y + 2,
                      w_box - 4, h_box - 4,
                      0, 0, 1, 1,
                      bg);

    // 2. Frame (units batch) – draw_dialog_frame enqueues into units_batch_gl
    draw_dialog_frame(x, y, w_box, h_box);

    // 3. Typewriter text – enqueues into text batches
    char visible[256];
    substring_visible(w->dialog_text, w->text_progress, visible);

    char wrapped[3][128];
    int line_count = 0;
    kingdom_wrap_text(visible, wrapped, w_box - 20, &line_count);

    int ty = y + 12;
    for (int i = 0; i < line_count; i++) {
        draw_text_gl(wrapped[i], x + 12, ty, COLOR_TEXT);
        ty += 16;
    }
}

static void kingdom_draw_resources(const KingdomState* k, const float flash[RES__COUNT]) {

    SDL_Color base = COLOR_TEXT;
    SDL_Color flash_col = COLOR_GOLD; // or yellowish

    SDL_Color col_pop  = (flash[RES_POPULATION] > 0.0f) ? flash_col : base;
    SDL_Color col_hap  = (flash[RES_HAPPINESS]  > 0.0f) ? flash_col : base;
    SDL_Color col_gold = (flash[RES_GOLD]       > 0.0f) ? flash_col : base;

    char buf[32];

    snprintf(buf, sizeof(buf), "Pop.: %d", k->population);
    draw_text_gl(buf, x_pop, y_pop, col_pop);

    snprintf(buf, sizeof(buf), "Hap.: %d", k->happiness);
    draw_text_gl(buf, x_hap, y_hap, col_hap);

    snprintf(buf, sizeof(buf), "Gold: %d", k->gold);
    draw_text_gl(buf, x_gold, y_gold, col_gold);
}

static inline int atlas_sector_index(uint8_t subtile_id, int sector_x, int sector_y) {
    int local_x = subtile_id % 16;
    int local_y = subtile_id / 16;
    return (sector_y * 16 + local_y) * 32 + (sector_x * 16 + local_x);
}

static inline void render_icon(uint8_t subtile_id, int world_x, int world_y) {

    int atlas_index = atlas_sector_index(subtile_id, 0, 1);

    int src_x = (atlas_index % 32) * SUBTILE_SIZE;
    int src_y = (atlas_index / 32) * SUBTILE_SIZE;

    float u0 = src_x / (float)atlas_terrain_width;
    float v0 = src_y / (float)atlas_terrain_height;
    float u1 = (src_x + SUBTILE_SIZE) / (float)atlas_terrain_width;
    float v1 = (src_y + SUBTILE_SIZE) / (float)atlas_terrain_height;

    batch_add_quad_gl(
        &terrain_batch_gl,
        world_x,
        world_y,
        SUBTILE_SIZE, SUBTILE_SIZE,
        u0, v0, u1, v1,
        COLOR_WHITE
    );
}

static void kingdom_draw_report_box(const KingdomGameWrapper* w) {

    const KingdomState* k = &w->state;

    char line_day[64];
    snprintf(line_day, sizeof(line_day),
             "Day %d report", k->day - 1);

    char line_pop[64];
    snprintf(line_pop, sizeof(line_pop),
             "Population %+d", k->daily_pop_change);

    char line_hap[64];
    snprintf(line_hap, sizeof(line_hap),
             "Happiness  %+d", k->daily_hap_change);

    char line_gold[64];
    snprintf(line_gold, sizeof(line_gold),
             "Gold       %+d", k->daily_gold_change);

    const char* mood;
    int dh = k->daily_hap_change;

    if (dh >= 6)      mood = "People are ecstatic,";
    else if (dh >= 3) mood = "People are happy,";
    else if (dh > -3) mood = "People are uneasy,";
    else if (dh > -6) mood = "People are sad,";
    else              mood = "People are in despair,";

    const char* trend =
    (k->natural_pop_change > 0) ? "the city is growing" :
    (k->natural_pop_change < 0) ? "the city is shrinking" :
    "the city remains same size";

    char trend1[32];
    char trend2[32];

    int len = strlen(trend);
    if (len <= 16) {
        strcpy(trend1, trend);
        trend2[0] = '\0';
    } else {
        strncpy(trend1, trend, 16);
        trend1[16] = '\0';
        strcpy(trend2, trend + 16);
    }

    const int slab_w = 150;

    int cx = (WINDOW_WIDTH - slab_w) / 2;

    int x_main = cx + 36;
    int x_mood = cx + 16;
    int y = 52;

    // Day line (alpha index 0)
    if (w->report_text_alpha[0] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[0] * 255)};
        draw_text_gl(line_day, x_main, y, c);
    }
    y += 36;

    // Population (alpha index 1)
    if (w->report_text_alpha[1] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[1] * 255)};
        render_icon(ICON_POPULATION, x_main - 12, y + 2);
        draw_text_gl(line_pop, x_main, y, c);
    }
    y += 18;

    // Happiness (alpha index 2)
    if (w->report_text_alpha[2] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[2] * 255)};
        render_icon(ICON_HAPPINESS, x_main - 12, y + 2);
        draw_text_gl(line_hap, x_main, y, c);
    }
    y += 18;

    // Gold (alpha index 3)
    if (w->report_text_alpha[3] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[3] * 255)};
        render_icon(ICON_GOLD, x_main - 12, y + 2);
        draw_text_gl(line_gold, x_main, y, c);
    }
    y += 36;

    // Mood (alpha index 4)
    if (w->report_text_alpha[4] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[4] * 255)};
        draw_text_gl(mood, x_mood, y, c);
    }
    y += 16;

    // Trend line 1 (alpha index 5)
    if (w->report_text_alpha[5] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[5] * 255)};
        draw_text_gl(trend1, x_mood, y, c);
    }
    y += 16;

    // Trend line 2 (alpha index 6)
    if (trend2[0] && w->report_text_alpha[6] > 0.0f) {
        SDL_Color c = {255,255,255,(Uint8)(w->report_text_alpha[6] * 255)};
        draw_text_gl(trend2, x_mood, y, c);
    }
}

// BUG "slide-in" of the scrolls is wrong, whateva...
static void render_daily_report_background(const KingdomGameWrapper* w) {

    const int slab_w = 150;
    const int slab_h = 190;

    const int scroll_top_w = 150;
    const int scroll_top_h = 140; // big scroll = TOP

    const int scroll_bottom_w = 150;
    const int scroll_bottom_h = 60;   // small scroll = BOTTOM

    // Center X
    int cx = (WINDOW_WIDTH - slab_w) / 2;

    // FINAL resting Y of the slab
    const float SLAB_FINAL_Y = 30.0f;

    // 🪦 Animate slab from -slab_h → SLAB_FINAL_Y
    float slab_y = -slab_h + w->report_slide * (SLAB_FINAL_Y + slab_h);

    // 📜 TOP SCROLL (big one)
    // Should overlap the slab from above
    float top_target_y = SLAB_FINAL_Y - scroll_bottom_h + 180;
    float top_y = -scroll_bottom_h + w->scroll_top_slide * (top_target_y + scroll_bottom_h);

    // 📜 BOTTOM SCROLL (small one)
    // Should overlap the slab from below
    float bottom_target_y = SLAB_FINAL_Y + slab_h - 180;
    float bot_y = WINDOW_HEIGHT + scroll_top_h
    - w->scroll_bottom_slide *
    (WINDOW_HEIGHT + scroll_top_h - bottom_target_y);

    // UVs
    UVRect uv_slab   = atlas_subregion_uv(  0,  0,  150, 190);
    UVRect uv_top    = atlas_subregion_uv(150,  0,  150,  60);  // BUG top/bottom? ye, i messed this up, whateva.
    UVRect uv_bottom = atlas_subregion_uv(150, 61,  150, 140);  // ye... y is 1 pixel off...

    // Draw slab
    batch_add_quad_gl(&clanker_bg_batch,
                      cx, slab_y,
                      slab_w, slab_h,
                      uv_slab.u0, uv_slab.v0, uv_slab.u1, uv_slab.v1,
                      COLOR_WHITE);

    // Draw scroll top (small)
    batch_add_quad_gl(&clanker_bg_batch,
                      cx, top_y,
                      scroll_bottom_w, scroll_bottom_h,
                      uv_top.u0, uv_top.v0, uv_top.u1, uv_top.v1,
                      COLOR_WHITE);

    // Draw scroll bottom (big)
    batch_add_quad_gl(&clanker_bg_batch,
                      cx, bot_y,
                      scroll_top_w, scroll_top_h,
                      uv_bottom.u0, uv_bottom.v0, uv_bottom.u1, uv_bottom.v1,
                      COLOR_WHITE);
}

static void wrap_banner_text(const char* src, char out[3][64], int* lines) {
    int len = strlen(src);
    int pos = 0;
    int line = 0;

    while (pos < len && line < 3) {
        int take = 16;
        if (pos + take > len) take = len - pos;

        strncpy(out[line], src + pos, take);
        out[line][take] = '\0';

        pos += take;
        line++;
    }

    *lines = line;
}

static void render_banner(const KingdomGameWrapper* w, float time_s) {
    (void)time_s;

    if (w->flow != FLOW_SAVE_BANNER || w->banner_count <= 0)
        return;

    const char* text = w->banner_text[w->banner_index];
    float a = w->banner_alpha;

    // Banner scroll size in pixels
    const int bw = 150;
    const int bh = 60;

    // Center horizontally at top of screen
    int x = (WINDOW_WIDTH - bw) / 2;
    int y = 0;

    // UVs for sub‑region b (150×60 at 150,0)
    UVRect uv = atlas_subregion_uv(150, 0, 150, 60);

    // Draw the scroll banner
    batch_add_quad_gl(&clanker_bg_batch,
                      x, y,
                      bw, bh,
                      uv.u0, uv.v0, uv.u1, uv.v1,
                      (SDL_Color){255,255,255,(Uint8)(a * 255)});

    // Banner text
    SDL_Color text_col = (SDL_Color){255,255,255,(Uint8)(a * 255)};

    char wrapped[3][64];
    int line_count = 0;
    wrap_banner_text(text, wrapped, &line_count);

    int ty = y + 15;
    for (int i = 0; i < line_count; ++i) {
        draw_text_gl(wrapped[i], x + 18, ty, text_col);
        ty += 14;
    }

}

static void flash_resource(KingdomGameWrapper* w, KingdomResource res) {
    if (res < 0 || res >= RES__COUNT) return;
    w->res_flash[res] = 0.25f; // 250 ms flash
}

static void spawn_resource_floating_text(int x, int y,
                                         const char* msg,
                                         SDL_Color color,
                                         IconID icon) {

    if (numFloatingTexts >= MAX_FLOATING_TEXTS) return;

    FloatingText* ft = &floatingTexts[numFloatingTexts++];

    strncpy(ft->text, msg, sizeof(ft->text));
    ft->text[sizeof(ft->text) - 1] = '\0';

    ft->x = x;
    ft->y = y;
    ft->frameCount = 60;
    ft->color = color;
    ft->screen_space = true;

    ft->has_icon = true;
    ft->icon = icon;
    ft->icon_offset_x = -12; // icon to the left of text
    ft->icon_offset_y = 0;
}

static void draw_floating_texts_gl(void) {
    int write = 0;

    for (int read = 0; read < numFloatingTexts; ++read) {
        FloatingText* ft = &floatingTexts[read];

        if (ft->frameCount <= 0) {
            continue;
        }

        float t = (float)(60 - ft->frameCount) / 60.0f;
        int offsetY = (int)(-20 * t * (1 - t));

        SDL_Color faded = (SDL_Color){
            ft->color.r,
            ft->color.g,
            ft->color.b,
            (Uint8)(ft->color.a * (1 - t))
        };

        int screen_x = ft->x;
        int screen_y = ft->y + offsetY;

        if (!ft->screen_space) {
            float cam_x = camera_get_x();
            float cam_y = camera_get_y();
            screen_x += (int)cam_x;
            screen_y += (int)cam_y;
        }

        // 1) Icon (batched into terrain_batch_gl)
        if (ft->has_icon) {
            int icon_x = screen_x + ft->icon_offset_x;
            int icon_y = screen_y + ft->icon_offset_y;
            render_icon((uint8_t)ft->icon, icon_x, icon_y);
        }

        // 2) Text (batched into text batches)
        draw_text_gl(ft->text, screen_x, screen_y, faded);

        ft->frameCount--;

        if (write != read) {
            floatingTexts[write] = *ft;
        }
        ++write;
    }

    numFloatingTexts = write;
}

// YES/NO menu
static void draw_yesno_menu(const KingdomGameWrapper* w, int cx, int cy) {
    // 1. Draw YES/NO icons
    for (int i = 0; i < 2; i++) {
        int mx = cx + YESNO_OFFSET_X[i];
        int my = cy + YESNO_OFFSET_Y[i];

        bool is_selected = (i == w->menu.selected);
        KingdomMenuSpriteInfo info = kingdom_yesno_sprites[i];

        int frame = kingdom_get_frame(info, is_selected);

        draw_sprite_gl(commands_sheet, frame, mx, my, false);
    }

    // 2. Draw label for selected option (YES/NO text sprite)
    KingdomMenuSpriteInfo selected_info = kingdom_yesno_sprites[w->menu.selected];
    if (selected_info.text_frame != -1) {
        int label_x = cx;
        int label_y = cy + 24; // below buttons
        draw_sprite_gl(commands_sheet, selected_info.text_frame, label_x, label_y, true);
    }
}

static void kingdom_render_gl(const KingdomState* state, KingdomGameWrapper* w) {

    float time_s = g_frame_time.ticks * 0.001f;

    // Clear all batches once at the start of this render
    batch_clear_gl(&clanker_bg_batch);
    batch_clear_gl(&units_batch_gl);
    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&terrain_batch_gl);
    batch_clear_gl(&cursor_batch_gl);
    batch_clear_gl(&ui_batch_commands);

    // 1. BACKGROUND (from Atlas)
    clanker_bg_batch.texture = w->bg_texture;

    UVRect uv = atlas_sector_uv(1); // sector 1 = throne room

    batch_add_quad_gl(&clanker_bg_batch,
                      0, 0,
                      WINDOW_WIDTH, WINDOW_HEIGHT,
                      uv.u0, uv.v0, uv.u1, uv.v1,
                      COLOR_WHITE);

    batch_flush_gl(&clanker_bg_batch,
                   g_programs[SHADER_BASIC],
                   0, 0, time_s,
                   g_off.width, g_off.height);

    // 2. HERO + NPC (units batch)
    draw_hero(w);

    if (w->npc_vis.npc_id != NPC_NONE)
        draw_npc(w, w->npc_frameToDraw);
    // (no flush yet)

    // 3. DAY/NIGHT OVERLAY (screen‑space tint, rect batch)
    {
        SDL_Color overlay = kingdom_get_day_night_overlay_from_hours(w->visual_hours);
        if (overlay.a > 0) {
            batch_add_quad_gl(&rect_batch_gl,
                              0.0f, 0.0f,
                              (float)WINDOW_WIDTH, (float)WINDOW_HEIGHT,
                              0, 0, 1, 1,
                              overlay);
        }
    }

    // 4. NPC DIALOG BOX (bottom of screen)
    if (w->dialog_active) {
        kingdom_draw_dialog_box(w);

        // YES/NO MENU (sprite buttons) – enqueues into ui_batch_commands
        if (w->menu.active) {
            draw_yesno_menu(w, YESNO_CENTER_X, YESNO_CENTER_Y);
            // (no flush here)
        }
    }

    // 5a. DAILY REPORT BOX (centered, modal) – rects + text
    if (w->report_active && w->report_text) {

        // ensure rect batch uses atlas texture
        clanker_bg_batch.texture = w->bg_texture;

        render_daily_report_background(w);
        kingdom_draw_report_box(w);
    }

    // 5b. BANNER (modal overlay)
    if (w->flow == FLOW_SAVE_BANNER) {
        // ensure rect batch uses atlas texture
        clanker_bg_batch.texture = w->bg_texture;
        render_banner(w, time_s);
    }
    // After drawing Daily Report and Banner, another flush.
    if (clanker_bg_batch.batch.vertex_count > 0) {
        batch_flush_gl(&clanker_bg_batch,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }

    // 6. FLOATING TEXTS (resource popups, over world/UI)
    // Uses terrain_batch_gl + text batches
    draw_floating_texts_gl();

    // 7a. RESOURCE HUD text (text batches)
    kingdom_draw_resources(state, w->res_flash);

    // 7b. ICONs (HUD + floating text icons already in terrain_batch_gl)
    render_icon(ICON_POPULATION, x_pop  -10, y_pop);
    render_icon(ICON_HAPPINESS,  x_hap  -10, y_hap);
    render_icon(ICON_GOLD,       x_gold -10, y_gold);

    // 8. CURSOR (very top layer, effects batch)
    render_cursor_gl();

    // CENTRALIZED FLUSHING
    // 1. Rects (backgrounds, overlays, dialog box bg)
    if (rect_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&rect_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }

    // 2. Units (hero, NPC, dialog frame, UI sprites)
    if (units_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&units_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }

    // 3. UI command sprites (YES/NO menu)
    if (ui_batch_commands.batch.vertex_count > 0) {
        batch_flush_gl(&ui_batch_commands,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }

    // 4. Terrain / HUD icons / floating text icons
    if (terrain_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&terrain_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }

    // 5. All text (dialog, banner, HUD, floating texts)
    flush_text_batches(g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);

    // 6. Cursor / effects was effects_batch_gl
    if (cursor_batch_gl.batch.vertex_count > 0) {
        batch_flush_gl(&cursor_batch_gl,
                       g_programs[SHADER_BASIC],
                       0, 0, time_s,
                       g_off.width, g_off.height);
    }
}
