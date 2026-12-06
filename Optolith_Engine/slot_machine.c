
//  slot_machine.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

// TODO BUG; SDL_QUIT should terminate the WHOLE game (not "just" the Slotmachine game)
#include "slot_machine.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "frame_time.h"
#include "OpenGL_offscreen.h"
#include "math_utils.h"
#include "rules.h"

#define OVERSHOOT_SYMBOLS       0.50f

// Core machine parameters Part 2
enum {  NUM_SYMBOLS         =   12,
        VISIBLE_ROWS        =    3,
        SPIN_COST           =   50  };
// Timing controls
enum {  MIN_SPINS_PER_REEL  =   18,
        MAX_SPINS_PER_REEL  =   28,
        BASE_SPIN_TIME_MS   = 1800,
        DECEL_TIME_MS       = 1000,
        STAGGER_DELAY_MS    =  420,
        BOUNCE_TIME_MS      =  220  };

// Presets
SlotConfig slotmachine1_cfg;
SlotConfig slotmachine2_cfg;

typedef enum {
    SYM_CHERRY, SYM_CHERRY_2, SYM_CHERRY_3,
    SYM_LEMON, SYM_ORANGE, SYM_PLUM,
    SYM_BELL, SYM_BAR, SYM_2BAR, SYM_3BAR,
    SYM_SEVEN, SYM_JACKPOT
} Symbol;

static const int payout_table[NUM_SYMBOLS] = {
    [SYM_CHERRY]   = 100,
    [SYM_CHERRY_2] = 200,
    [SYM_CHERRY_3] = 300,
    [SYM_LEMON]    = 400,
    [SYM_ORANGE]   = 500,
    [SYM_PLUM]     = 600,
    [SYM_BELL]     = 800,
    [SYM_BAR]      = 1000,
    [SYM_2BAR]     = 2000,
    [SYM_3BAR]     = 3000,
    [SYM_SEVEN]    = 7000,
    [SYM_JACKPOT]  = 10000
};

// Helpers
static float clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }
static float ease_out_quint(float t) { t = clamp01(t); return 1.0f - powf(1.0f - t, 5.0f); }
static float ease_out_quad(float t) { t = clamp01(t); return 1.0f - (1.0f - t) * (1.0f - t); }
static int wrap_int(int x) { return (x % NUM_SYMBOLS + NUM_SYMBOLS) % NUM_SYMBOLS; }

static int evaluate_payout(Symbol a, Symbol b, Symbol c) {
    if (a == b && b == c) {
        if (a == SYM_BAR || a == SYM_2BAR || a == SYM_3BAR) return payout_table[SYM_BAR];
        return payout_table[a];
    }
    bool is_bar_a = (a == SYM_BAR || a == SYM_2BAR || a == SYM_3BAR);
    bool is_bar_b = (b == SYM_BAR || b == SYM_2BAR || b == SYM_3BAR);
    bool is_bar_c = (c == SYM_BAR || c == SYM_2BAR || c == SYM_3BAR);
    if (is_bar_a && is_bar_b && is_bar_c) return payout_table[SYM_BAR] / 2;

    bool is_cherry_a = (a == SYM_CHERRY || a == SYM_CHERRY_2 || a == SYM_CHERRY_3);
    bool is_cherry_b = (b == SYM_CHERRY || b == SYM_CHERRY_2 || b == SYM_CHERRY_3);
    bool is_cherry_c = (c == SYM_CHERRY || c == SYM_CHERRY_2 || c == SYM_CHERRY_3);
    int cherries = (is_cherry_a ? 1 : 0) + (is_cherry_b ? 1 : 0) + (is_cherry_c ? 1 : 0);

    if ((is_cherry_a && is_cherry_b && is_cherry_c) && a != b && b != c && a != c) {
        return SPIN_COST * 5;
    }
    if (cherries == 2) return SPIN_COST;
    if (cherries == 3) return SPIN_COST * 3;
    return 0;
}

static float frand_range(float a, float b) {
    int span1000 = (int)((b - a) * 1000.0f);
    if (span1000 <= 0) span1000 = 1;
    return a + (rng_range(&world_rng, span1000 + 1) / 1000.0f);
}

void slot_machine_init(SlotMachineState* s, const SlotConfig* cfg,
                       GLTexture symbols, GLTexture chassis,
                       GLTexture lever, GLTexture currency,
                       Kaempfer* hero)
{
    if (!s) return;
    s->cfg = cfg ? cfg : &slotmachine2_cfg;

    s->symbols_tex  = symbols;
    s->chassis_tex  = chassis;
    s->lever_tex    = lever;
    s->currency_tex = currency;

    s->hero_ref = hero;
    s->gold = (hero ? hero->gold : PLAYER_GOLD);
    s->player.gold = s->gold;

    s->spinning = false;
    s->lever_pulling = false;
    s->lever_frame = 0;
    s->last_payout = 0;
    s->bankrupt_active = false;
    s->bankrupt_start = 0;
    s->cashout_active = false;
    s->cashout_start = 0;
    s->defeat_msg[0] = '\0';
    s->win_flash_active = false;
    s->hud_anim_start = 0;

    for (int i = 0; i < NUM_REELS; i++) {
        float start = (float)rng_range(&world_rng, NUM_SYMBOLS);
        s->reel_pos[i] = start;
        s->reel_start_pos[i] = start;
        s->reel_target_pos[i] = start;
        s->reel_overshoot_pos[i] = start;
        s->reel_start_time[i] = 0;
        s->reel_fullspeed_end[i] = 0;
        s->reel_decel_end[i] = 0;
        s->reel_stop_time[i] = 0;
        s->reel_locked[i] = false;
        s->reel_elapsed[i] = 0.0f;
    }
    for (int i = 0; i < MAX_PARTICLES; i++) {
        s->particles[i].active = false;
        s->particles[i].type = 0;
        s->particles[i].x = s->particles[i].y = 0.0f;
        s->particles[i].vx = s->particles[i].vy = 0.0f;
        s->particles[i].life = 0.0f;
    }

    s->burst_remaining = 0;
    s->burst_size = 0;
    s->burst_next_time = 0;

    s->last_update = g_frame_time.ticks;
}

void slot_machine_shutdown(SlotMachineState* s) {
    if (!s) return;
    // GLTexture ownership is external in main engine — don’t delete here.
    // Sync gold back to hero if present.
    if (s->hero_ref) {
        if (s->gold < 0) s->gold = 0;
        s->hero_ref->gold = s->gold;
    }
}

static void start_spin(SlotMachineState* s) {
    if (s->spinning) return;
    if (s->gold < SPIN_COST) {
        if (!s->bankrupt_active) {
            s->bankrupt_active = true;
            s->bankrupt_start = g_frame_time.ticks;
            play_sound("defeat_1");
            Mix_FadeOutMusic(GAMEOVER_DURATION_MS);
        }
        return;
    }

    s->gold -= SPIN_COST;
    s->player.gold = s->gold;
    s->spinning = true;
    s->lever_pulling = true;
    s->lever_start = g_frame_time.ticks;
    s->lever_frame = 1;
    s->last_payout = 0;
    s->lever_elapsed = 0.0f;
    for (int i = 0; i < NUM_REELS; i++) {
        s->reel_locked[i] = false;
        s->reel_elapsed[i] = 0.0f;
    }
    play_sound("shuriken");

    Uint32 now = g_frame_time.ticks;
    for (int i = 0; i < NUM_REELS; i++) {
        s->reel_start_time[i]    = now;
        s->reel_fullspeed_end[i] = s->reel_start_time[i] + BASE_SPIN_TIME_MS;
        s->reel_decel_end[i]     = s->reel_fullspeed_end[i] + DECEL_TIME_MS + (STAGGER_DELAY_MS * i);
        s->reel_stop_time[i]     = s->reel_decel_end[i] + BOUNCE_TIME_MS;

        int target_middle = (int)rng_range(&world_rng, NUM_SYMBOLS);
        int target_top = wrap_int(target_middle - 1);
        int bias = i * 2;
        int extra_spins = MIN_SPINS_PER_REEL +
                          (int)rng_range(&world_rng, (MAX_SPINS_PER_REEL - MIN_SPINS_PER_REEL + 1)) +
                          bias;

        s->reel_start_pos[i] = s->reel_pos[i];
        s->reel_target_pos[i] = (int)(s->reel_start_pos[i] + (extra_spins * NUM_SYMBOLS) + target_top);
        s->reel_overshoot_pos[i] = s->reel_target_pos[i] + OVERSHOOT_SYMBOLS;
    }
}


void handle_input_slot(SlotMachineState* s, SDL_Event* e) {
    if (!s || !e) return;

    if (e->type == SDL_KEYDOWN) {
        switch (e->key.keysym.sym) {
            case SDLK_SPACE:
            case SDLK_RETURN:
                if (!s->cashout_active && !s->bankrupt_active) start_spin(s);
                break;
            case SDLK_ESCAPE:
                if (!s->cashout_active) {
                    s->cashout_active = true;
                    s->cashout_start = g_frame_time.ticks;
                    play_sound("succubus_laugh");
                    Mix_FadeOutMusic(GAMEOVER_DURATION_MS);
                }
                break;
            default: break;
        }
    }

    if (e->type == SDL_MOUSEMOTION) {
        int mx = e->motion.x / SCALE;
        int my = e->motion.y / SCALE;
        SDL_Rect leverRect = { 268, 0, 64, 324 };
        s->lever_hovered = (mx >= leverRect.x && mx < leverRect.x + leverRect.w &&
        my >= leverRect.y && my < leverRect.y + leverRect.h);
    }

    if (e->type == SDL_MOUSEBUTTONUP && e->button.button == SDL_BUTTON_LEFT) {
        int mx = e->button.x / SCALE;
        int my = e->button.y / SCALE;
        SDL_Rect leverRect = { 268, 0, 64, 324 };
        if (mx >= leverRect.x && mx < leverRect.x + leverRect.w &&
            my >= leverRect.y && my < leverRect.y + leverRect.h) {
            if (!s->cashout_active && !s->bankrupt_active) {
                start_spin(s);
            }
        }
    }
}

static void update_lever(SlotMachineState* s, float dt) {
    if (!s->lever_pulling) return;
    int prev = s->lever_frame;
    s->lever_elapsed += dt * 1000.0f;
    if (s->lever_elapsed < 200.0f) {
        float t = s->lever_elapsed / 200.0f;
        s->lever_frame = (int)(t * 5.0f);
    } else if (s->lever_elapsed < 400.0f) {
        s->lever_frame = 5;
    } else if (s->lever_elapsed < 1000.0f) {
        float t = (s->lever_elapsed - 400.0f) / 600.0f;
        s->lever_frame = 5 - (int)(t * 5.0f);
    } else {
        s->lever_pulling = false;
        s->lever_frame = 0;
        s->lever_elapsed = 0.0f;
    }
    if (prev != s->lever_frame) {
        if (s->lever_frame == 5) play_sound("flail_crack");
        else if (prev == 1 && s->lever_frame == 0) play_sound("fist_punch");
    }
}

static void update_reels(SlotMachineState* s, float dt) {
    if (!s->spinning) return;

    bool all_stopped = true;
    for (int i = 0; i < NUM_REELS; i++) {
        s->reel_elapsed[i] += dt * 1000.0f;
        float start_pos = s->reel_start_pos[i];
        float target_pos = s->reel_target_pos[i];
        float overshoot = s->reel_overshoot_pos[i];

        if (s->reel_elapsed[i] < (s->reel_fullspeed_end[i] - s->reel_start_time[i])) {
            all_stopped = false;
            float total = (float)(s->reel_fullspeed_end[i] - s->reel_start_time[i]);
            float t = clamp01(s->reel_elapsed[i] / total);
            float fraction = 0.7f * t;
            s->reel_pos[i] = start_pos + (target_pos - start_pos) * fraction;
        } else if (s->reel_elapsed[i] < (s->reel_decel_end[i] - s->reel_start_time[i])) {
            all_stopped = false;
            float phase = (float)(s->reel_decel_end[i] - s->reel_fullspeed_end[i]);
            float t = clamp01((s->reel_elapsed[i] - (s->reel_fullspeed_end[i] - s->reel_start_time[i])) / phase);
            float eased = ease_out_quint(t);
            float mid_start_pos = start_pos + (target_pos - start_pos) * 0.7f;
            s->reel_pos[i] = mid_start_pos + (overshoot - mid_start_pos) * eased;
        } else if (s->reel_elapsed[i] < (s->reel_stop_time[i] - s->reel_start_time[i])) {
            all_stopped = false;
            float phase = (float)(s->reel_stop_time[i] - s->reel_decel_end[i]);
            float t = clamp01((s->reel_elapsed[i] - (s->reel_decel_end[i] - s->reel_start_time[i])) / phase);
            float eased = ease_out_quad(t);
            s->reel_pos[i] = overshoot + (target_pos - overshoot) * eased;
        } else {
            s->reel_pos[i] = (float)((int)target_pos);
            if (!s->reel_locked[i]) {
                s->reel_locked[i] = true;
                Uint8 left  = (i == 0) ? 255 : (i == 1 ? 128 : 32);
                Uint8 right = (i == 2) ? 255 : (i == 1 ? 128 : 32);
                play_sound_with_volume_and_pan("heal", MIX_MAX_VOLUME/2, left, right);
            }
        }
    }

    if (all_stopped) {
        s->spinning = false;
        Symbol mid[NUM_REELS];
        for (int i = 0; i < NUM_REELS; i++) {
            int top = (int)s->reel_pos[i];
            mid[i] = (Symbol)wrap_int(top + 1);
        }

        int payout = evaluate_payout(mid[0], mid[1], mid[2]);
        s->last_payout = payout;
        play_sound("miss");

        if (payout > 0) {
            s->gold += payout;
            s->player.gold = s->gold;
            play_sound("victory_1");
            s->win_flash_active = true;
            s->win_flash_start = g_frame_time.ticks;
            s->hud_anim_start = g_frame_time.ticks;
            s->defeat_msg[0] = '\0';

            int strength = s->last_payout / SPIN_COST;
            s->burst_remaining = clamp(3 + strength / 2, 3, 20);
            s->burst_size      = clamp(6 + strength / 4, 6, 24);
            s->burst_next_time = g_frame_time.ticks;
        } else {
            static const char* defeat_msgs[] = {
                "LOST","FAILURE","TRY AGAIN","BUST","NO LUCK","DEFEAT","NO WIN","NEXT TIME", "THIS IS A BUG?"
            };
            int choice = (int)rng_range(&world_rng, (int)(sizeof(defeat_msgs)/sizeof(defeat_msgs[0])));
            snprintf(s->defeat_msg, sizeof(s->defeat_msg), "%s", defeat_msgs[choice]);
        }
    }
}

static void spawn_burst(SlotMachineState* s) {
    const float start_y = WINDOW_HEIGHT - 40.0f;
    const float left_x  = 84.0f;
    const float right_x = WINDOW_WIDTH - 92.0f;

    int spawned = 0;
    for (int i = 0; i < MAX_PARTICLES && spawned < s->burst_size; i++) {
        if (s->particles[i].active) continue;
        s->particles[i].active = true;
        s->particles[i].type = rng_range(&world_rng, 6);

        bool left = (spawned % 2 == 0);
        s->particles[i].x = left ? left_x : right_x;
        s->particles[i].y = start_y;

        float base_vx = left ? frand_range(80.0f, 140.0f) : frand_range(-140.0f, -80.0f);
        float jitter_vx = frand_range(-30.0f, 30.0f);
        s->particles[i].vx = base_vx + jitter_vx;

        s->particles[i].vy = frand_range(-280.0f, -380.0f);
        s->particles[i].life = frand_range(1.2f, 2.2f);
        spawned++;
    }
    Uint8 leftVol  = 128 + rng_range(&world_rng, 128);
    Uint8 rightVol = 128 + rng_range(&world_rng, 128);
    play_sound_with_volume_and_pan("coin", MIX_MAX_VOLUME/2, leftVol, rightVol);
}

static void update_particle_bursts(SlotMachineState* s) {
    if (s->burst_remaining > 0 && g_frame_time.ticks >= s->burst_next_time) {
        spawn_burst(s);
        s->burst_remaining--;
        s->burst_next_time = g_frame_time.ticks + 100;
    }
}

static void update_particles(SlotMachineState* s, float dt) {
    const float gravity = 420.0f;
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!s->particles[i].active) continue;
        s->particles[i].x += s->particles[i].vx * dt;
        s->particles[i].y += s->particles[i].vy * dt;
        s->particles[i].vy += gravity * dt;
        s->particles[i].life -= dt;
        if (s->particles[i].life <= 0.0f || s->particles[i].y > WINDOW_HEIGHT + 24.0f) {
            s->particles[i].active = false;
        }
    }
}

void update_game_state_slot(SlotMachineState* s) {
    if (!s) return;
    Uint32 now = g_frame_time.ticks;
    float dt = (now - s->last_update) / 1000.0f;
    if (dt < 0.0f) dt = 0.0f;
    s->last_update = now;

    if (s->bankrupt_active) {
        if (g_frame_time.ticks - s->bankrupt_start >= GAMEOVER_DURATION_MS) {
            // Finished state; GameState wrapper will pop
        }
        return;
    }
    if (s->cashout_active) {
        if (g_frame_time.ticks - s->cashout_start >= GAMEOVER_DURATION_MS) {
            // Finished state; GameState wrapper will pop
        }
        return;
    }

    update_lever(s, dt);
    update_reels(s, dt);
    update_particles(s, dt);
    update_particle_bursts(s);
}

// Rendering (OpenGL)
static void add_textured_quad(SpriteBatchGL* sb, float x, float y, float w, float h,
                              float u0, float v0, float u1, float v1) {
    batch_add_quad_gl(sb, x, y, w, h, u0, v0, u1, v1, COLOR_WHITE);
}

static void draw_chassis_gl(SlotMachineState* s, SpriteBatchGL* sb) {
    if (!s->chassis_tex.id) return; // NOTE: old res: 320x224 -> new res: 384x216 = ISSUE!
    add_textured_quad(sb, 0, 0, 320/*WINDOW_WIDTH*/, 224/*WINDOW_HEIGHT*/, 0.0f, 0.0f, 1.0f, 1.0f); // NOTE: quickfix; TODO: fix all magic numbers to fit the new res.
}
// TODO...
// Stop using magic pixel numbers.
// Start using normalized (0–1) coordinates or resolution‑relative scaling.

static void draw_symbol_gl(SlotMachineState* s, Symbol sym, int x, int y) {
    if (!s->symbols_tex.id) return;
    int row = 0, col = 0;
    switch (sym) {
        case SYM_SEVEN:    row = 0; col = 0; break;
        case SYM_BELL:     row = 0; col = 1; break;
        case SYM_ORANGE:   row = 0; col = 2; break;
        case SYM_PLUM:     row = 0; col = 3; break;
        case SYM_CHERRY:   row = 1; col = 0; break;
        case SYM_CHERRY_2: row = 1; col = 1; break;
        case SYM_CHERRY_3: row = 1; col = 2; break;
        case SYM_LEMON:    row = 2; col = 3; break;
        case SYM_BAR:      row = 3; col = 1; break;
        case SYM_2BAR:     row = 3; col = 2; break;
        case SYM_3BAR:     row = 3; col = 3; break;
        case SYM_JACKPOT:  row = 3; col = 0; break;
    }

    int pad = s->cfg->pad;
    int stride = s->cfg->stride;
    float px0 = (float)(pad + col * stride);
    float py0 = (float)(pad + row * stride);
    float pw  = (float)(stride - pad);
    float ph  = (float)(stride - pad);

    float atlasW = (float)(stride * 4);
    float atlasH = (float)(stride * 4);
    float u0 = px0 / atlasW;
    float v0 = py0 / atlasH;
    float u1 = (px0 + pw) / atlasW;
    float v1 = (py0 + ph) / atlasH;

    SpriteBatchGL sb;
    memset(&sb, 0, sizeof(sb));
    batch_init_gl(&sb, s->symbols_tex, 8);  // TODO refactor!
    sb.batch.debug_name = "slot_symbol_sb";

    add_textured_quad(&sb,
                      (float)x, (float)y,
                      (float)s->cfg->symbol_w, (float)s->cfg->symbol_h,
                      u0, v0, u1, v1);

    batch_flush_gl(&sb, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width, (float)g_off.height);
    batch_free_gl(&sb); // TODO
}

static void draw_lever_gl(SlotMachineState* s, int frame) {
    if (!s->lever_tex.id) return;
    int srcW = 64, srcH = 324;
    float atlasW = (float)(srcW * 6); // 6 frames
    float u0 = (float)(frame * srcW) / atlasW;
    float v0 = 0.0f;
    float u1 = (float)((frame+1) * srcW) / atlasW;
    float v1 = (float)srcH / atlasW;

    SDL_Color tint = s->lever_hovered ? (SDL_Color){255, 255, 0, 128} : COLOR_WHITE;

    SpriteBatchGL sb;
    memset(&sb, 0, sizeof(sb));
    batch_init_gl(&sb, s->lever_tex, 1);    // TODO
    sb.batch.debug_name = "slot_lever_sb";

    batch_add_quad_gl(&sb,
                      268.0f, 0.0f, 64.0f, 324.0f,
                      u0, v0, u1, v1, tint);

    batch_flush_gl(&sb, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width, (float)g_off.height);
    batch_free_gl(&sb); // TODO
}

static void render_particles_gl(SlotMachineState* s) {
    if (!s->currency_tex.id) return;

    SpriteBatchGL sb;
    memset(&sb, 0, sizeof(sb));
    batch_init_gl(&sb, s->currency_tex, MAX_PARTICLES); // TODO
    sb.batch.debug_name = "slot_particles_sb";

    int texW = s->currency_tex.width;
    int texH = s->currency_tex.height;

    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!s->particles[i].active) continue;
        int t = s->particles[i].type; // 0..5

        int srcX = t * 24;
        int srcY = 0;
        int srcW = 24;
        int srcH = 24;

        float u0 = (float)srcX / texW;
        float v0 = (float)srcY / texH;
        float u1 = (float)(srcX + srcW) / texW;
        float v1 = (float)(srcY + srcH) / texH;

        float norm = clamp01(s->particles[i].life / 2.0f);
        Uint8 alpha = (Uint8)(255.0f * norm);
        SDL_Color color = {255,255,255,alpha};

        batch_add_quad_gl(&sb,
                          s->particles[i].x, s->particles[i].y,
                          24.0f, 24.0f,
                          u0, v0, u1, v1,
                          color);
    }

    batch_flush_gl(&sb, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width, (float)g_off.height);
    batch_free_gl(&sb); // TODO
}

static void draw_hud_gl(SlotMachineState* s) {
    char buf[64];
    snprintf(buf, sizeof(buf), "GOLD: %d", s->gold);
    draw_text_gl(buf, s->cfg->hud_gold_x, s->cfg->hud_gold_y, COLOR_GOLD);

    if (s->spinning) {
        draw_text_gl("SPINNING...", s->cfg->hud_spin_x, s->cfg->hud_spin_y, (SDL_Color){180,220,255,255});
    } else if (s->last_payout > 0) {
        char p[64];
        snprintf(p, sizeof(p), "WIN: %d", s->last_payout);
        Uint32 elapsed = g_frame_time.ticks - s->hud_anim_start;
        float t = (elapsed % 1000) / 1000.0f;
        //Uint8 intensity = (Uint8)(200 + 55 * sinf(t * 2.0f * M_PI));
        Uint8 intensity = (Uint8)(200 + 55 * sinf(t * 2.0f * M_PI_F));

        SDL_Color pulse = { intensity, 250, 200, 255 };
        draw_text_gl(p, s->cfg->hud_win_x, s->cfg->hud_win_y, pulse);
    } else if (s->defeat_msg[0] != '\0') {
        draw_text_gl(s->defeat_msg, s->cfg->hud_defeat_x, s->cfg->hud_defeat_y, COLOR_LIGHTGRAY);
    }
}

void render_frame_gl_slot(SlotMachineState* s) {
    if (!s) return;

    batch_clear_gl(&rect_batch_gl);
    batch_clear_gl(&cursor_batch_gl);

    // Clip region: emulate via scissor
    glEnable(GL_SCISSOR_TEST);
    glScissor(s->cfg->reel_x, g_off.height - (s->cfg->reel_y + VISIBLE_ROWS * s->cfg->symbol_h),
              NUM_REELS * s->cfg->symbol_w + (NUM_REELS - 1) * s->cfg->reel_gap,
              VISIBLE_ROWS * s->cfg->symbol_h);

    for (int r = 0; r < NUM_REELS; r++) {
        float pos = s->reel_pos[r];
        int base;
        float frac;

        if (s->reel_locked[r]) {
            base = (int)s->reel_target_pos[r];
            frac = 0.0f;
        } else if (s->reel_elapsed[r] > (s->reel_decel_end[r] - s->reel_start_time[r])) {
            base = (int)s->reel_target_pos[r];
            frac = pos - base;
        } else {
            base = (int)pos;
            frac = pos - base;
        }

        float yoff = frac * s->cfg->symbol_h;
        int x = s->cfg->reel_x + r * (s->cfg->symbol_w + s->cfg->reel_gap);
        for (int row = -1; row <= VISIBLE_ROWS; row++) {
            int idx = wrap_int(base + row);
            float sy = s->cfg->reel_y + row * s->cfg->symbol_h + yoff;
            draw_symbol_gl(s, (Symbol)idx, x, (int)sy);
        }
    }
    glDisable(GL_SCISSOR_TEST);

    // Win flash highlight (middle row)
    if (s->win_flash_active) {
        Uint32 elapsed = g_frame_time.ticks - s->win_flash_start;
        if (elapsed < 500) {
            for (int r = 0; r < NUM_REELS; r++) {
                int x = s->cfg->reel_x + r * (s->cfg->symbol_w + s->cfg->reel_gap);
                int y = s->cfg->reel_y + s->cfg->symbol_h;
                draw_rect_gl(x, y, s->cfg->symbol_w, s->cfg->symbol_h, COLOR_TILE_OVERLAY);
            }
        } else {
            s->win_flash_active = false;
        }
    }

    // Background/chassis and lever
    {
        SpriteBatchGL sb;
        memset(&sb, 0, sizeof(sb));
        batch_init_gl(&sb, s->chassis_tex, 1);
        sb.batch.debug_name = "slot_chassis_sb";

        draw_chassis_gl(s, &sb);

        batch_flush_gl(&sb, g_programs[SHADER_BASIC],
                       0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                       (float)g_off.width, (float)g_off.height);
        batch_free_gl(&sb);
    }
    draw_lever_gl(s, s->lever_frame);

    // HUD and particles
    draw_hud_gl(s);
    render_particles_gl(s);

    // Overlays
    if (s->bankrupt_active) {
        // Dim background
        draw_rect_gl(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, COLOR_SHADOW);
        // Red box
        int w = WINDOW_WIDTH - 100;
        int h = 80;
        int bx = 60, by = WINDOW_HEIGHT/2 - h/2;
        draw_rect_gl(bx, by, w, h, COLOR_FLASH_RED);
        draw_text_gl("BANKRUPT!", bx + 80, by + 20, COLOR_WHITE);
        draw_text_gl("Not enough gold to spin.", bx + 30, by + 52, COLOR_LABEL);
    }

    if (s->cashout_active) {
        draw_rect_gl(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, COLOR_FILL_SHADOW);
        int w = WINDOW_WIDTH - 100;
        int h = 80;
        int bx = 60, by = WINDOW_HEIGHT/2 - h/2;
        draw_rect_gl(bx, by, w, h, (SDL_Color){0,120,0,96});
        draw_text_gl("CASHING OUT...", bx + 60, by + 20, COLOR_WHITE);
        char buf[64];
        snprintf(buf, sizeof(buf), "Final Gold: %d", s->gold);
        draw_text_gl(buf, bx + 40, by + 52, COLOR_LABEL);
    }

    batch_flush_gl(&rect_batch_gl, g_programs[SHADER_COLOR],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width,
                   (float)g_off.height);

    flush_text_batches(g_programs[SHADER_BASIC],
                       0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                       (float)g_off.width,
                       (float)g_off.height);

    // Cursor was effects_batch_gl
    render_cursor_gl();
    batch_flush_gl(&cursor_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, g_frame_time.ticks * 0.001f,
                   (float)g_off.width,
                   (float)g_off.height);
}

