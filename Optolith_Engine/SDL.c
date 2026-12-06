
// SDL.c (GL-backed init)

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "SDL.h"
#include "OpenGL_init.h"
#include "OpenGL_offscreen.h"
#include "asset_loader.h"
#include "asset_manager.h"
#include "OpenGL_context.h"
#include "renderer_init.h"

struct AssetPack* g_assets = NULL;

RuntimeConfig g_cfg = {
    .window_width  = 384,
    .window_height = 216,
    .scale         = 5,
    .tile_size     = 24,
    .sound_volume_steps = 1,
    .music_volume_steps = 1,
    .fullscreen = true,   // main game default
    .use_depth  = false   // main game is 2D by default
};

static int clamp_int(int v, int min, int max) {
    if (v < min) return min;
    if (v > max) return max;
    return v;
}

void apply_main_game_config(void) {
    g_cfg.scale              = clamp_int(g_cfg.scale, 1, 10);
    g_cfg.sound_volume_steps = clamp_int(g_cfg.sound_volume_steps, 0, 4);
    g_cfg.music_volume_steps = clamp_int(g_cfg.music_volume_steps, 0, 4);

    g_cfg.window_width  = 384;
    g_cfg.window_height = 216;
    g_cfg.tile_size     = 24;

    g_cfg.use_depth  = false;

    g_app.width  = g_cfg.window_width;
    g_app.height = g_cfg.window_height;

    gl_offscreen_resize(&g_off, g_cfg.window_width, g_cfg.window_height);

    SDL_SetWindowSize(
        g_app.window,
        g_cfg.window_width  * g_cfg.scale,
        g_cfg.window_height * g_cfg.scale
    );

    apply_fullscreen_mode();
}

void apply_shaia_config(void) {
    g_cfg.window_width  = 640;
    g_cfg.window_height = 360;
    g_cfg.scale         = clamp_int(g_cfg.scale, 1, 10);    // TODO add Shaia Options menu
    g_cfg.tile_size     = 32;

    g_cfg.use_depth  = false;

    g_cfg.sound_volume_steps = clamp_int(g_cfg.sound_volume_steps, 0, 4);
    g_cfg.music_volume_steps = clamp_int(g_cfg.music_volume_steps, 0, 4);

    g_cfg.fullscreen    = g_cfg.fullscreen; // or clamp if you ever allow more states

    g_app.width  = g_cfg.window_width;
    g_app.height = g_cfg.window_height;

    gl_offscreen_resize(&g_off, g_cfg.window_width, g_cfg.window_height);

    SDL_SetWindowSize(
        g_app.window,
        g_cfg.window_width * g_cfg.scale,
        g_cfg.window_height * g_cfg.scale
    );

    apply_fullscreen_mode();
}

void apply_metzler_config(void) {
    g_cfg.scale              = clamp_int(g_cfg.scale, 1, 10);
    g_cfg.sound_volume_steps = clamp_int(g_cfg.sound_volume_steps, 0, 4);
    g_cfg.music_volume_steps = clamp_int(g_cfg.music_volume_steps, 0, 4);

    g_cfg.use_depth  = true;

    g_cfg.window_width  = 384;
    g_cfg.window_height = 216;
    g_cfg.tile_size     = 24;

    g_app.width  = g_cfg.window_width;
    g_app.height = g_cfg.window_height;

    gl_offscreen_resize(&g_off, g_cfg.window_width, g_cfg.window_height);

    SDL_SetWindowSize(
        g_app.window,
        g_cfg.window_width  * g_cfg.scale,
        g_cfg.window_height * g_cfg.scale
    );

    apply_fullscreen_mode();
}

void apply_fullscreen_mode(void) {
    if (g_cfg.fullscreen) {
        SDL_SetWindowFullscreen(g_app.window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        SDL_SetWindowBordered(g_app.window, SDL_FALSE);
        //SDL_SetWindowGrab(g_app.window, SDL_TRUE);
        SDL_SetWindowGrab(g_app.window, SDL_FALSE); //TEST
        SDL_ShowCursor(SDL_DISABLE);
    } else {
        SDL_SetWindowFullscreen(g_app.window, 0);
        SDL_SetWindowBordered(g_app.window, SDL_TRUE);
        SDL_SetWindowGrab(g_app.window, SDL_FALSE);
        //SDL_ShowCursor(SDL_ENABLE); dont need it.
        SDL_ShowCursor(SDL_DISABLE);
    }
}

TTF_Font* default_font = NULL;
void* default_font_mem = NULL;
SDL_RWops* default_font_rw = NULL;

static MusicEntry music_cache[MAX_MUSIC];
static int music_count = 0;

static Mix_Music* background_music = NULL;
static SoundEntry sound_cache[MAX_SOUNDS];
static int sound_count = 0;

void preload_sound(const char* name, const char* path) {
    if (sound_count >= MAX_SOUNDS) return;

    // Strip "Assets/" prefix if present
    if (strncmp(path, "Assets/", 7) == 0)
        path += 7;

    // Load from asset pack
    Mix_Chunk* chunk = asset_load_sound(path);
    if (!chunk) {
        printf("🔴 Failed to load sound %s\n", path);
        return;
    }

    sound_cache[sound_count++] = (SoundEntry){ name, chunk };
}

void preload_music(const char* name, const char* path) {
    if (music_count >= MAX_MUSIC) return;

    if (strncmp(path, "Assets/", 7) == 0)
        path += 7;

    void* mem = NULL;
    Mix_Music* mus = asset_load_music(path, &mem);

    if (!mus) {
        printf("🔴 Music load failed: %s\n", path);
        return;
    }

    music_cache[music_count++] = (MusicEntry){ name, mus, mem };
}


// 🎧 SOUND
void play_sound(const char* name) {
    // Default: 100% per-sound volume, centered
    play_sound_with_volume_and_pan(name, MIX_MAX_VOLUME, 255, 255);
}

int play_sound_with_volume_and_pan(const char* name, int volume, Uint8 left, Uint8 right) {
    if (!name || sound_count <= 0) {
        printf("⚠️ play_sound: No sounds loaded or invalid name.\n");
        return -1;
    }

    for (int i = 0; i < sound_count; i++) {
        if (!sound_cache[i].name || !sound_cache[i].chunk)
            continue;

        if (strcmp(name, sound_cache[i].name) == 0) {

            Mix_Chunk* chunk = sound_cache[i].chunk;

            int channel = Mix_PlayChannel(-1, chunk, 0);
            if (channel == -1) {
                printf("⚠️ Failed to play sound '%s': %s\n", name, Mix_GetError());
                return -1;
            }

            // GLOBAL SOUND VOLUME (0–4 steps)
            int global = (g_cfg.sound_volume_steps * MIX_MAX_VOLUME) / 4;

            // Combine per-sound volume with global volume
            int adjusted = (volume * global) / MIX_MAX_VOLUME;

            if (adjusted < 0) adjusted = 0;
            if (adjusted > MIX_MAX_VOLUME) adjusted = MIX_MAX_VOLUME;

            Mix_Volume(channel, adjusted);
            Mix_SetPanning(channel, left, right);

            return channel;
        }
    }

    printf("⚠️ Sound '%s' not found in cache.\n", name);
    return -1;
}

void play_sound_on_channel(const char* name, int channel) {
    if (!name || sound_count <= 0) {
        printf("⚠️ play_sound_on_channel: Invalid input.\n");
        return;
    }

    for (int i = 0; i < sound_count; i++) {
        if (!sound_cache[i].name || !sound_cache[i].chunk)
            continue;

        if (strcmp(name, sound_cache[i].name) == 0) {

            Mix_Chunk* chunk = sound_cache[i].chunk;

            if (channel >= 0)
                Mix_HaltChannel(channel);

            int used = Mix_PlayChannel(channel, chunk, 0);
            if (used == -1) {
                printf("⚠️ Failed to play sound '%s': %s\n", name, Mix_GetError());
                return;
            }

            // GLOBAL VOLUME
            int global = (g_cfg.sound_volume_steps * MIX_MAX_VOLUME) / 4;
            Mix_Volume(used, global);
            return;
        }
    }

    printf("⚠️ Sound '%s' not found in cache.\n", name);
}

void play_sound_looping(const char* name, int channel) {
    for (int i = 0; i < sound_count; i++) {
        if (strcmp(name, sound_cache[i].name) == 0) {

            Mix_HaltChannel(channel);

            int used = Mix_PlayChannel(channel, sound_cache[i].chunk, -1);
            if (used == -1) {
                printf("⚠️ Failed to loop sound '%s': %s\n", name, Mix_GetError());
                return;
            }

            int global = (g_cfg.sound_volume_steps * MIX_MAX_VOLUME) / 4;
            Mix_Volume(used, global);
            return;
        }
    }
}

//  🎵 MUSIC
void play_music(const char* name) {
    if (!name || music_count <= 0) {
        printf("⚠️ play_music: No music loaded or invalid name.\n");
        return;
    }

    for (int i = 0; i < music_count; i++) {
        if (strcmp(name, music_cache[i].name) == 0) {

            Mix_Music* new_track = music_cache[i].track;
            if (!new_track) {
                printf("⚠️ Music '%s' is NULL — skipping playback.\n", name);
                return;
            }

            Mix_HaltMusic();
            background_music = new_track;

            // ------------------------------------------------------------
            // GLOBAL MUSIC VOLUME (0–4 steps)
            // ------------------------------------------------------------
            int music_vol = (g_cfg.music_volume_steps * MIX_MAX_VOLUME) / 4;
            Mix_VolumeMusic(music_vol);

            if (Mix_PlayMusic(background_music, 0) == -1) {
                printf("⚠️ Failed to play music '%s': %s\n", name, Mix_GetError());
            }

            return;
        }
    }

    printf("⚠️ Music '%s' not found in cache.\n", name);
}

void play_music_endless(const char* name) {
    if (!name || music_count <= 0) {
        printf("⚠️ play_music_endless: No music loaded or invalid name.\n");
        return;
    }

    for (int i = 0; i < music_count; i++) {
        if (strcmp(name, music_cache[i].name) == 0) {

            Mix_Music* new_track = music_cache[i].track;
            if (!new_track) {
                printf("⚠️ Music '%s' is NULL — skipping playback.\n", name);
                return;
            }

            Mix_HaltMusic();
            background_music = new_track;

            // GLOBAL MUSIC VOLUME
            int music_vol = (g_cfg.music_volume_steps * MIX_MAX_VOLUME) / 4;
            Mix_VolumeMusic(music_vol);

            if (Mix_PlayMusic(background_music, -1) == -1) {
                printf("⚠️ Failed to play endless music '%s': %s\n", name, Mix_GetError());
            }

            return;
        }
    }

    printf("⚠️ Music '%s' not found in cache.\n", name);
}

// MAX_SOUNDS ~65/128 atm?
void preload_all_sounds() {
    // Combat & system sounds
    preload_sound("open",                   "Assets/menu_open.wav");
    preload_sound("nav",                    "Assets/menu_nav.wav");
    preload_sound("confirm",                "Assets/menu_confirm.wav");
    preload_sound("hit",                    "Assets/hit.wav");
    preload_sound("crit",                   "Assets/crit.wav");
    preload_sound("scroll",                 "Assets/scroll.wav");
    preload_sound("error",                  "Assets/error.wav");
    preload_sound("level_up",               "Assets/level_up.wav");
    preload_sound("magic_blaze",            "Assets/magic_blaze.wav");
    preload_sound("magic_freeze",           "Assets/magic_freeze.wav");
    preload_sound("coin",                   "Assets/coin.wav");
    preload_sound("miss",                   "Assets/miss.wav");
    preload_sound("found",                  "Assets/found.wav");
    preload_sound("mysterious",             "Assets/mysterious.wav");
    preload_sound("door",                   "Assets/door.wav");
    preload_sound("heal",                   "Assets/heal.wav");
    preload_sound("stairs",                 "Assets/stairs.wav");
    preload_sound("woosh",                  "Assets/woosh.wav");
    preload_sound("rolling_boulder",        "Assets/rolling_boulder.wav");
    preload_sound("footsteps",              "Assets/footsteps.wav");
    preload_sound("wing_flap",              "Assets/wing_flap.wav");
    preload_sound("water_swim",             "Assets/water_swim.wav");
    preload_sound("power_off",              "Assets/power_off.wav");
    preload_sound("heartbeat",              "Assets/heartbeat.wav");
    preload_sound("lazer",                  "Assets/lazer.wav");
    preload_sound("lightning_strike",       "Assets/lightning_strike.wav");
    // Musik like
    preload_sound("defeat_1",               "Assets/defeat_1.wav");
    preload_sound("defeat_2",               "Assets/defeat_2.wav");
    preload_sound("Funeral_March",          "Assets/Funeral_March.wav");
    preload_sound("victory_1",              "Assets/victory_1.wav");
    preload_sound("victory_2",              "Assets/victory_2.wav");
    // Projectiles
    preload_sound("arrow",                  "Assets/arrow.wav");
    preload_sound("slash_sound",            "Assets/slash_sound.wav");
    preload_sound("flail_crack",            "Assets/flail_crack.wav");
    preload_sound("fist_punch",             "Assets/fist_punch.wav");
    preload_sound("spear_thrust",           "Assets/spear_thrust.wav");
    preload_sound("fangs_bite",             "Assets/fangs.wav");
    preload_sound("shuriken",               "Assets/shuriken.wav");
    // Ambient monster sounds
    preload_sound("skeleton_roar",          "Assets/skeleton_roar.wav");
    preload_sound("megabat_pigeon",         "Assets/megabat_pigeon.wav");
    preload_sound("succubus_laugh",         "Assets/succubus_laugh.wav");
    preload_sound("kraken_roar",            "Assets/kraken_roar.wav");
    preload_sound("npc_mumble_female",      "Assets/npc_mumble_female.wav");
    preload_sound("npc_mumble_male",        "Assets/npc_mumble_male.wav");
    preload_sound("speak",                  "Assets/Speak.wav");
    // Wurm Game sounds
    preload_sound("UP",                     "Assets/UP.wav");
    preload_sound("RIGHT",                  "Assets/RIGHT.wav");
    preload_sound("DOWN",                   "Assets/DOWN.wav");
    preload_sound("LEFT",                   "Assets/LEFT.wav");
    preload_sound("850i_Starter",           "Assets/850i_Starter.wav");
    preload_sound("850i",                   "Assets/850i.wav");
    preload_sound("850i_2",                 "Assets/850i_2.wav");
    preload_sound("Turbo_Blow_Off",         "Assets/Turbo_Blow_Off.wav");
    // Kingdom Game sounds
    // Male   YES/NO
    preload_sound("HmHm",                   "Assets/HmHm.wav");
    preload_sound("nani",                   "Assets/nani.wav");
    // Female YES/NO
    preload_sound("UwU_YES",                "Assets/UwU_YES.wav");
    preload_sound("Uh_Oh",                  "Assets/Uh_Oh.wav");
    // Robot  YES/NO
    preload_sound("Affirmative",            "Assets/Affirmative.wav");
    preload_sound("Access_denied",          "Assets/Access_denied.wav");
    // Shaia sounds
    preload_sound("shimatta",               "Assets/shimatta.wav");
    preload_sound("speed_booster_start",    "Assets/speed_booster_start.wav");
    preload_sound("shine_ready",            "Assets/shine_ready.wav");
    preload_sound("shine_launch",           "Assets/shine_launch.wav");
    // Death Metzler sounds
    preload_sound("pistol_fire",            "Assets/pistol_fire.wav");
    preload_sound("enemy_hit",              "Assets/enemy_hit.wav");
    preload_sound("player_hurt",            "Assets/player_hurt.wav");
    preload_sound("door_open",              "Assets/door_open.wav");
    preload_sound("door_close",             "Assets/door_close.wav");
}

// MAX_MUSIC ~22/24
void preload_all_music() {
    // Main Game
    preload_music("beautiful_forest",       "Assets/beautiful_forest.ogg"); // & Chess_intro_state
    preload_music("calmbgm",                "Assets/calmbgm.ogg");
    preload_music("caravan",                "Assets/caravan.ogg");
    preload_music("forest",                 "Assets/forest.ogg");
    preload_music("happy_tune",             "Assets/happy_tune.ogg");
    preload_music("underwater",             "Assets/underwater.ogg");
    preload_music("world_map",              "Assets/world_map.ogg");
    preload_music("snowfall",               "Assets/snowfall.ogg");
    //Starter Menu
    preload_music("vampire_piano",          "Assets/vampire_piano.ogg");
    //Clanker & Fresser
    preload_music("boss_battle_2_intro",    "Assets/boss_battle_2_intro.ogg");
    preload_music("boss_battle_2_loop",     "Assets/boss_battle_2_loop.ogg");
    //Slotmachine
    preload_music("lonely_witch",           "Assets/lonely_witch.ogg");
    preload_music("red_curtain",            "Assets/red_curtain.ogg");
    //Chess & TRON
    preload_music("night_of_the_streets",   "Assets/night_of_the_streets.ogg");
    preload_music("true_love",              "Assets/true_love.ogg");
    //Wurm
    preload_music("leap",                   "Assets/leap.ogg");
    preload_music("boss_battle_5",          "Assets/boss_battle_5.ogg");
    preload_music("heartofmachine",         "Assets/heartofmachine.ogg");
    preload_music("opening_theme",          "Assets/opening_theme.ogg"); // unused
    //Kingdom
    preload_music("space",                  "Assets/space.ogg");
    preload_music("antares",                "Assets/antares.ogg");
    //Death Metzler
    preload_music("At_Dooms_Gate",         "Assets/At_Dooms_Gate.ogg");
}

void free_sounds() {
    for (int i = 0; i < sound_count; i++) {
        if (sound_cache[i].chunk) {
            Mix_FreeChunk(sound_cache[i].chunk);
            sound_cache[i].chunk = NULL;
        }
        sound_cache[i].name = NULL;
    }

    // ✅ Clear entire cache memory for WASM safety
    memset(sound_cache, 0, sizeof(sound_cache));
    sound_count = 0;

    printf("🧹 Freed all sounds\n");
}

void free_music() {
    Mix_HookMusicFinished(NULL);
    Mix_HaltMusic();

    for (int i = 0; i < music_count; i++) {
        if (music_cache[i].track) {
            Mix_FreeMusic(music_cache[i].track);
        }
        if (music_cache[i].data) {
            free(music_cache[i].data);   // <-- FIXED LEAK
        }
        music_cache[i].track = NULL;
        music_cache[i].data = NULL;
        music_cache[i].name = NULL;
    }

    memset(music_cache, 0, sizeof(music_cache));
    music_count = 0;

    printf("🧹 Freed all music\n");
}

// 🎮
SDL_GameController* g_controller = NULL;

static void open_first_available_controller(void) {
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (SDL_IsGameController(i)) {
            g_controller = SDL_GameControllerOpen(i);
            if (g_controller) {
                printf("Controller connected: %s\n",
                       SDL_GameControllerName(g_controller));
            }
            break;
        }
    }
}

static bool sdl_subsystems_init() {
    printf("🍺 Init: SDL video+audio…\n");
    //if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) < 0) {
        printf("❌ SDL init failed: %s\n", SDL_GetError());
        return false;
    }
    printf("SDL_NumJoysticks() = %d\n", SDL_NumJoysticks());

    SDL_ShowCursor(SDL_DISABLE);

    printf("🍺 Init: SDL_mixer…\n");
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 512) < 0) {
        printf("❌ Mixer init failed: %s\n", Mix_GetError());
        return false;
    }
    Mix_AllocateChannels(128);
    if (!(Mix_Init(MIX_INIT_OGG) & MIX_INIT_OGG)) {
        printf("❌ Mixer OGG support failed: %s\n", Mix_GetError());
        return false;
    }

    printf("🍺 Init: SDL_ttf…\n");
    if (TTF_Init() < 0) {
        printf("❌ TTF init failed: %s\n", TTF_GetError());
        return false;
    }

    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");

    printf("🍺 Init: Default font…\n");
    default_font = load_font("Assets/PressStart2P-Regular.ttf", 8);

    if (!default_font) {
        printf("❌ Failed to load default font\n");
        return false;
    }

    // 🎮
    SDL_GameControllerEventState(SDL_ENABLE);
    open_first_available_controller();

    printf("🏁 SDL/GL initialization complete\n");
    return true;
}


bool sdl_init(const char* title, int w, int h) {

    g_assets = asset_pack_open("Assets.pak");
    if (!g_assets) {
        printf("❌ Failed to open Assets.pak\n");
        return false;
    }
    asset_manager_init(g_assets);

    if (!sdl_subsystems_init()) return false;               // SDL, mixer, TTF, SDL.c
    if (!gl_init(&g_app, title, w, h, SCALE)) return false; // GL context,      init_gl.c
    if (!renderer_init(w, h)) return false;                 // GL assets,       initialisation.c
    return true;
}

void sdl_shutdown() {
    // 🎮 Close controller if open
    if (g_controller) {
        SDL_GameControllerClose(g_controller);
        g_controller = NULL;
    }
    renderer_shutdown();    // initialisation.c
    Mix_HaltChannel(-1);
    free_sounds();
    free_music();           // does stop_music();
    free_font(&default_font);
    TTF_Quit();
    Mix_Quit();
    Mix_CloseAudio();
    asset_manager_shutdown();
    asset_pack_close(g_assets);
    SDL_Quit();

}
