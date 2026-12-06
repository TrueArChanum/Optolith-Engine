
//  shaia_HUD.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "OpenGL_offscreen.h"
#include "asset_manager.h"
#include "frame_time.h"
#include "shaia_rules.h"
#include "shaia_game.h"
#include "shaia_HUD.h"
#include "SDL.h"
#include "OpenGL_shaders.h"

static const float HUD_SCALE = 1.333333f; // NOTE: this does affect the HUD placement too!

// COLOR MAPPING FOR SHAIA CONDITIONS
static SDL_Color get_condition_color_gl(ShaiaCondition cond,
                                        Uint32 wound_time,
                                        Uint32 current_time) {

    int alpha = 192;

    // Blink for anything >= INJURY
    if (cond >= C_INJURY && wound_time > 0 && current_time - wound_time < 2000) {
        alpha = ((current_time / 200) % 2) ? 128 : 64;
    }

    switch (cond) {
        case C_UNINJURED:    return (SDL_Color){  0, 255,   0, alpha};
        case C_SCRATCH:      return (SDL_Color){ 64, 255,  64, alpha};
        case C_INJURY:       return (SDL_Color){  0,   0, 255, alpha};
        case C_WOUND:        return (SDL_Color){255, 255,   0, alpha};
        case C_GRAVE_WOUND:  return (SDL_Color){255, 128,   0, alpha};
        case C_MORTAL_WOUND: return (SDL_Color){255,   0,   0, alpha};
        case C_FATAL_WOUND:  return (SDL_Color){  0,   0,   0, alpha};
        default:             return (SDL_Color){128, 128, 128, alpha};
    }
}

// ZONE RECT DEFINITIONS (LEFT HUD)
static void build_zone_rects_left(int x, int y, SDL_Rect zones[]) {

    zones[Z_LEFT_FOOT]       = (SDL_Rect){x + 5,  y + 42, 4, 6};
    zones[Z_RIGHT_FOOT]      = (SDL_Rect){x + 15, y + 42, 4, 6};

    zones[Z_LEFT_SHIN]       = (SDL_Rect){x + 6,  y + 36, 4, 6};
    zones[Z_RIGHT_SHIN]      = (SDL_Rect){x + 14, y + 36, 4, 6};

    zones[Z_LEFT_THIGH]      = (SDL_Rect){x + 7,  y + 30, 4, 6};
    zones[Z_RIGHT_THIGH]     = (SDL_Rect){x + 13, y + 30, 4, 6};

    zones[Z_LEFT_UPPER_ARM]  = (SDL_Rect){x + 3,  y + 20, 3, 6};
    zones[Z_RIGHT_UPPER_ARM] = (SDL_Rect){x + 18, y + 20, 3, 6};

    zones[Z_LEFT_FOREARM]    = (SDL_Rect){x + 4,  y + 26, 3, 3};
    zones[Z_RIGHT_FOREARM]   = (SDL_Rect){x + 17, y + 26, 3, 3};

    zones[Z_LEFT_HAND]       = (SDL_Rect){x + 3,  y + 29, 3, 3};
    zones[Z_RIGHT_HAND]      = (SDL_Rect){x + 18, y + 29, 3, 3};

    zones[Z_LEFT_SHOULDER]   = (SDL_Rect){x + 5,  y + 18, 4, 2};
    zones[Z_RIGHT_SHOULDER]  = (SDL_Rect){x + 16, y + 18, 4, 2};

    zones[Z_CHEST]           = (SDL_Rect){x + 8,  y + 18, 8, 6};
    zones[Z_BACK]            = (SDL_Rect){x + 7,  y + 18,10, 7};

    zones[Z_ABDOMEN]         = (SDL_Rect){x + 8,  y + 24, 8, 6};

    zones[Z_SKULL]           = (SDL_Rect){x + 7,  y +  6, 9, 9};
    zones[Z_FACE]            = (SDL_Rect){x + 9,  y +  8, 5, 5};
    zones[Z_NECK]            = (SDL_Rect){x +10,  y + 15, 4, 3};
}

// ZONE RECT DEFINITIONS (RIGHT HUD)
static void build_zone_rects_right(int x, int y, SDL_Rect zones[]) {
    // Same layout, just positioned on the right side
    build_zone_rects_left(x, y, zones);
}

// DRAW PLAYER HUD (LEFT SIDE)
void shaia_draw_hud_gl(const Entity* player) {

    if (!player) return;

    int hud_x = 2 + 48; // NOTE: 2 + 48 will be scaled to 66.6!
    //int hud_y = WINDOW_HEIGHT - HUD_HEIGHT - 2 - 64 - 12;
    int hud_y = 2 - 3;      // NOTE: should be 1.5; but 2 is almost 1.5, right?

    SDL_Rect zones[Z_COUNT];
    build_zone_rects_left(hud_x, hud_y, zones);

    // Draw order: back first, then torso, then limbs, then head
    ShaiaHitZone draw_order[Z_COUNT] = {
        Z_BACK,
        Z_SKULL,
        Z_ABDOMEN,
        Z_CHEST,
        Z_FACE,
        Z_NECK,
        Z_LEFT_FOOT, Z_RIGHT_FOOT,
        Z_LEFT_SHIN, Z_RIGHT_SHIN,
        Z_LEFT_THIGH, Z_RIGHT_THIGH,
        Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
        Z_LEFT_FOREARM,   Z_RIGHT_FOREARM,
        Z_LEFT_HAND,      Z_RIGHT_HAND,
        Z_LEFT_SHOULDER,  Z_RIGHT_SHOULDER
    };

    Uint32 now = g_frame_time.ticks;

    batch_clear_gl(&shaia_hud_batch_gl);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_white.id);
    glUniform1i(glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex"), 0);

    for (int i = 0; i < Z_COUNT; ++i) {
        ShaiaHitZone zone = draw_order[i];
        ShaiaCondition cond = player->zoneCondition[zone];

        SDL_Color color = get_condition_color_gl(cond, 0, now);
        SDL_Rect r = zones[zone];

        batch_add_quad_gl(&shaia_hud_batch_gl,
                          r.x * HUD_SCALE,
                          r.y * HUD_SCALE,
                          r.w * HUD_SCALE,
                          r.h * HUD_SCALE,
                          0, 0, 1, 1, color);

    }

    float t = g_frame_time.ticks * 0.001f;
    batch_flush_gl(&shaia_hud_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, t, (float)g_off.width, (float)g_off.height);
}

// DRAW ENEMY HUD (RIGHT SIDE)
void shaia_draw_enemy_hud_right_gl(const Entity* enemy) {

    if (!enemy) return;

    int hud_x = (WINDOW_WIDTH - HUD_WIDTH - 2 - 64) / HUD_SCALE;
    //int hud_y = WINDOW_HEIGHT - HUD_HEIGHT - 2 - 64 - 12;
    int hud_y = 2 - 3;

    SDL_Rect zones[Z_COUNT];
    build_zone_rects_right(hud_x, hud_y, zones);

    ShaiaHitZone draw_order[Z_COUNT] = {
        Z_BACK,
        Z_SKULL,
        Z_ABDOMEN,
        Z_CHEST,
        Z_FACE,
        Z_NECK,
        Z_LEFT_FOOT, Z_RIGHT_FOOT,
        Z_LEFT_SHIN, Z_RIGHT_SHIN,
        Z_LEFT_THIGH, Z_RIGHT_THIGH,
        Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
        Z_LEFT_FOREARM,   Z_RIGHT_FOREARM,
        Z_LEFT_HAND,      Z_RIGHT_HAND,
        Z_LEFT_SHOULDER,  Z_RIGHT_SHOULDER
    };

    Uint32 now = g_frame_time.ticks;

    batch_clear_gl(&shaia_hud_batch_gl);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_white.id);
    glUniform1i(glGetUniformLocation(g_programs[SHADER_BASIC], "u_tex"), 0);

    for (int i = 0; i < Z_COUNT; ++i) {
        ShaiaHitZone zone = draw_order[i];
        ShaiaCondition cond = enemy->zoneCondition[zone];

        SDL_Color color = get_condition_color_gl(cond, 0, now);
        SDL_Rect r = zones[zone];

        batch_add_quad_gl(&shaia_hud_batch_gl,
                          r.x * HUD_SCALE,
                          r.y * HUD_SCALE,
                          r.w * HUD_SCALE,
                          r.h * HUD_SCALE,
                          0, 0, 1, 1, color);

    }

    float t = g_frame_time.ticks * 0.001f;
    batch_flush_gl(&shaia_hud_batch_gl, g_programs[SHADER_BASIC],
                   0.0f, 0.0f, t, (float)g_off.width, (float)g_off.height);
}

// PORTRAIT / FACES
ShaiaPortraitAtlas g_shaia_portraits;

static int shaia_get_total_severity(const Entity* e) {

    int max_severity = 0;
    //int sum_severity = 0;

    for (uint8_t i = 0; i < Z_COUNT; ++i) {
        ShaiaCondition c = e->zoneCondition[i];
        int s = shaia_condition_severity(c);

        if (s > max_severity)
            max_severity = s;

        //sum_severity += s;
    }

    // You can use either:
    // - max_severity → “worst single wound”
    // - sum_severity → “overall trauma”
    // For portrait, max_severity usually feels better.
    return max_severity;
}

static ShaiaEmotion shaia_compute_emotion(const Entity* e) {

    // 0) Enemy portrait logic
    if (!e->is_player) {
        if (e->state == STATE_DEATH || e->dead)
            return EMO_RIP;

        return EMO_SKELETON;
    }

    // Hero logic below
    // 1) Hard state-based overrides
    switch (e->state) {
        case STATE_ATTACK: return EMO_RAGE;
        case STATE_HITSTUN:
        case STATE_HITSTUN_LIGHT:
        case STATE_HITSTUN_HEAVY:
            return EMO_PAIN;
        case STATE_DEATH:
            return EMO_RIP;
        case STATE_JUMP:
            return EMO_JOY;
        default:
            break;
    }
    // 2) Death / unconscious from rules
    if (e->dead)
        return EMO_RIP;

    if (e->unconscious)
        return EMO_GURUGURU; // TODO Add new face with missing teeth instead xD
    // 3) Wound-based emotion
    int sev = shaia_get_total_severity(e);

    if (sev >= 5) return EMO_PAIN;  // MORTAL & FATAL_WOUND
    if (sev >= 3) return EMO_FUNSU; // GRAVE_WOUND
    // 4) Default “okay-ish”
    return EMO_BADASS;
}

void shaia_update_portrait(Entity* e, float dt) {

    if (e->portrait_timer > 0.0f)
        e->portrait_timer -= dt;

    ShaiaEmotion desired = shaia_compute_emotion(e);

    if (e->portrait_timer <= 0.0f && desired != e->portrait_emotion) {
        e->portrait_emotion = desired;
        e->portrait_timer = 0.4f;
    }
}

void shaia_render_portrait_gl(const Entity* player, int x, int y) {

    if (!player) return;

    ShaiaEmotion emo = player->portrait_emotion;
    ShaiaFrame* fr = &g_shaia_portraits.frames[emo];

    //float scale = 48.0f / (float)fr->width; // Looks bad...
    float scale = 1.0f;   // full 64×64

    batch_clear_gl(&shaia_face_batch_gl);
    batch_set_texture_gl(&shaia_face_batch_gl, fr->tex.id);

    batch_add_quad_gl(
        &shaia_face_batch_gl,
        (float)x, (float)y,
                      fr->width * scale,
                      fr->height * scale,
                      fr->u0, fr->v0,
                      fr->u1, fr->v1,
                      (SDL_Color){255,255,255,255}
    );

    float t = g_frame_time.ticks * 0.001f;

    batch_flush_gl(&shaia_face_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0, t,
                   (float)g_off.width,
                   (float)g_off.height);
}

// Load spritesheet


bool shaia_load_portraits(void) {

    // Strip "Assets/" prefix if present
    const char* txt_path = "Assets/Atlas_Shaia_Faces.txt";
    const char* png_path = "Assets/Atlas_Shaia_Faces.png";

    if (strncmp(txt_path, "Assets/", 7) == 0) txt_path += 7;
    if (strncmp(png_path, "Assets/", 7) == 0) png_path += 7;

    //
    // 1) Load TXT metadata from asset pack
    //
    uint32_t txt_size = 0;
    uint8_t* txt_data = asset_load_raw(txt_path, &txt_size);
    if (!txt_data) {
        SDL_Log("❌ Failed to load portrait metadata: %s", txt_path);
        return false;
    }

    // Ensure null-terminated buffer
    char* text = malloc(txt_size + 1);
    memcpy(text, txt_data, txt_size);
    text[txt_size] = '\0';
    free(txt_data);

    //
    // 2) Parse header lines
    //
    int sprite_size = 0, padding = 0, rows = 0, cols = 0;

    char* cursor = text;
    sscanf(cursor, "sprite_size %d", &sprite_size);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "padding %d", &padding);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "rows %d", &rows);
    cursor = strchr(cursor, '\n') + 1;

    sscanf(cursor, "cols %d", &cols);
    cursor = strchr(cursor, '\n') + 1;

    //
    // 3) Load PNG from asset pack
    //
    g_shaia_portraits.tex = asset_load_texture(png_path);
    if (!g_shaia_portraits.tex.id) {
        SDL_Log("❌ Failed to load portrait atlas texture: %s", png_path);
        free(text);
        return false;
    }

    //
    // 4) Parse each portrait entry
    //
    char name[128];
    int col = 0, row = 0;

    while (sscanf(cursor, "%127s %d %d", name, &col, &row) == 3)
    {
        ShaiaEmotion emo = EMO_COUNT;

        if      (strcmp(name, "00_face_badass") == 0) emo = EMO_BADASS;
        else if (strcmp(name, "01_face_normal") == 0) emo = EMO_NORMAL;
        else if (strcmp(name, "02_face_Joy") == 0)    emo = EMO_JOY;
        else if (strcmp(name, "05_face_rage") == 0)   emo = EMO_RAGE;
        else if (strcmp(name, "08_face_funsu") == 0)  emo = EMO_FUNSU;
        else if (strcmp(name, "09_face_doya") == 0)   emo = EMO_DOYA;
        else if (strcmp(name, "14_face_painful") == 0) emo = EMO_PAIN;
        else if (strcmp(name, "98_face_guruguru") == 0) emo = EMO_GURUGURU;
        else if (strcmp(name, "99_face_RIP") == 0)      emo = EMO_RIP;
        else if (strcmp(name, "XX_face_skeleton") == 0) emo = EMO_SKELETON;

        if (emo != EMO_COUNT)
        {
            ShaiaFrame* fr = &g_shaia_portraits.frames[emo];

            fr->tex = g_shaia_portraits.tex;
            fr->width  = sprite_size;
            fr->height = sprite_size;

            float atlas_w = cols * sprite_size;
            float atlas_h = rows * sprite_size;

            float px = col * sprite_size;
            float py = row * sprite_size;

            fr->u0 = px / atlas_w;
            fr->v0 = py / atlas_h;
            fr->u1 = (px + sprite_size) / atlas_w;
            fr->v1 = (py + sprite_size) / atlas_h;
        }

        // Move to next line
        char* next = strchr(cursor, '\n');
        if (!next) break;
        cursor = next + 1;
    }

    free(text);
    return true;
}

void shaia_free_portraits(void) {

    if (g_shaia_portraits.tex.id) {
        glDeleteTextures(1, &g_shaia_portraits.tex.id);
        g_shaia_portraits.tex.id = 0;
    }
}



/* TODO
You can extend the skeleton portrait into a full multi‑frame “enemy portrait animation system” without touching the hero logic.
The key is to separate **enemy portrait states** from **hero portrait states**, because right now your portrait system is built around Shaia’s emotions only.

The cleanest way to add animated or state‑specific enemy faces is to introduce a **second portrait atlas** (or a second frame table) dedicated to enemies,
and then route enemy portrait rendering through that instead of the Shaia atlas.

---

## 🧩 What you have today
Your portrait system assumes:

- One atlas (`g_shaia_portraits`)
- One enum (`ShaiaEmotion`)
- One frame per emotion
- One logic path (`shaia_compute_emotion`)
- One renderer (`shaia_render_portrait_gl`)

This works for Shaia, but it cannot scale to:

- Multiple enemy types
- Multiple enemy portrait frames
- Animated enemy portraits
- State‑specific enemy portraits

Because the system is hard‑coded around Shaia’s emotions.

---

## 🧩 What you want
For the skeleton enemy:

- A base skeleton face (already working)
- Additional frames for:
- Attack
- Hitstun
- Jump
- Pain
- Rage
- Idle
- Death (RIP already exists)
- Possibly animated frames (e.g., blinking, breathing)

This requires a **parallel portrait system** for enemies.

---

## 🧩 The correct architecture going forward

### 1. Create a new enum for enemy portrait states
Do **not** reuse ShaiaEmotion.

```c
typedef enum {
    ENEMY_FACE_IDLE,
    ENEMY_FACE_ATTACK,
    ENEMY_FACE_HIT,
    ENEMY_FACE_JUMP,
    ENEMY_FACE_DEATH,
    ENEMY_FACE_COUNT
} EnemyFace;
```

This gives you clean separation.

---

### 2. Create a second portrait atlas for enemies
Add:

```c
typedef struct {
    GLTexture tex;
    ShaiaFrame frames[ENEMY_FACE_COUNT];
} EnemyPortraitAtlas;

extern EnemyPortraitAtlas g_enemy_portraits;
```

Load it from:

```
Assets/Atlas_Enemy_Faces.txt
Assets/Atlas_Enemy_Faces.png
```

This keeps your Shaia atlas untouched.

---

### 3. Add a compute function for enemy portrait state
Instead of forcing everything into `shaia_compute_emotion()`, add:

```c
EnemyFace enemy_compute_face(const Entity* e) {
    if (e->state == STATE_DEATH || e->dead)
        return ENEMY_FACE_DEATH;

    switch (e->state) {
        case STATE_ATTACK: return ENEMY_FACE_ATTACK;
        case STATE_HITSTUN:
        case STATE_HITSTUN_LIGHT:
        case STATE_HITSTUN_HEAVY:
            return ENEMY_FACE_HIT;
        case STATE_JUMP: return ENEMY_FACE_JUMP;
        default: return ENEMY_FACE_IDLE;
    }
}
```

This gives you full control over enemy portrait behavior.

---

### 4. Update enemy portrait state in the update loop
Add:

```c
if (!e->is_player) {
    e->enemy_face = enemy_compute_face(e);
}
```

You can also add timers, transitions, etc.

---

### 5. Add a renderer for enemy portraits
Do **not** reuse `shaia_render_portrait_gl()`.

Add:

```c
void enemy_render_portrait_gl(const Entity* e, int x, int y) {
    EnemyFace face = e->enemy_face;
    ShaiaFrame* fr = &g_enemy_portraits.frames[face];

    batch_clear_gl(&shaia_face_batch_gl);
    batch_set_texture_gl(&shaia_face_batch_gl, fr->tex.id);

    batch_add_quad_gl(
        &shaia_face_batch_gl,
        x, y,
        fr->width, fr->height,
        fr->u0, fr->v0,
        fr->u1, fr->v1,
        (SDL_Color){255,255,255,255}
    );

    float t = g_frame_time.ticks * 0.001f;
    batch_flush_gl(&shaia_face_batch_gl,
                   g_programs[SHADER_BASIC],
                   0, 0, t,
                   (float)g_off.width,
                   (float)g_off.height);
}
```

---

### 6. Use the new renderer in your main render loop
Replace:

```c
shaia_render_portrait_gl(e, px, py);
```

With:

```c
enemy_render_portrait_gl(e, px, py);
```

---

## 🧩 Result
You now have:

### Hero (Shaia)
- Uses ShaiaEmotion
- Uses g_shaia_portraits
- Uses shaia_render_portrait_gl()

### Enemies
- Use EnemyFace
- Use g_enemy_portraits
- Use enemy_render_portrait_gl()
- Can have as many frames as you want
- Can animate
- Can be different per enemy type

---
*/


