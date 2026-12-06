
// music.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "music.h"
#include "SDL.h"
#include <string.h>
#include <stdio.h>

// 🎶 Available tracks
static const char* track_options[] = {
    "beautiful_forest",
    "calmbgm",
    "caravan",
    "forest",
    "happy_tune",
    "snowfall",
    "underwater",
    "world_map"
};

#define TRACK_COUNT (sizeof(track_options) / sizeof(track_options[0]))

// ✅ Safe copy helper
static void copy_track_name(char* dst, size_t dst_size, const char* src) {
    if (!dst || dst_size == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t len = strlen(src);
    if (len >= dst_size) len = dst_size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

// 🔔 Callback state pointer (set during initialize_music_system / cleared on deactivate)
static MusicState* g_music_state = NULL;

// 🔔 Callback when music finishes
static void on_music_finished(void) {
    MusicState* music = g_music_state;
    if (!music || !music->music_active) return;

    printf("🔂 Track '%s' finished (%d remaining)\n",
           music->current_track, music->loops_remaining);

    if (music->loops_remaining > 0) {
        music->loops_remaining--;
    }

    if (music->loops_remaining > 0) {
        // Replay same track
        play_music(music->current_track);
    } else {
        // Pick a new track different from current
        const char* new_track = NULL;
        for (int attempts = 0; attempts < 10; attempts++) {
            int index = safe_rng_range(&world_rng, TRACK_COUNT);
            if (strcmp(track_options[index], music->current_track) != 0) {
                new_track = track_options[index];
                break;
            }
        }
        if (!new_track) new_track = music->current_track;

        printf("🔁 Switching from '%s' to '%s'\n", music->current_track, new_track);

        copy_track_name(music->current_track, sizeof(music->current_track), new_track);

        int loops = safe_rng_range(&world_rng, 4);
        music->loops_remaining = (loops > 0) ? loops : 1;

        play_music(music->current_track);
    }
}

// 🚀 Initialize music system and register callback
void initialize_music_system(MusicState* music) {
    if (!music) return;

    // Pick first track
    int track_index = safe_rng_range(&world_rng, TRACK_COUNT);
    const char* first_track = track_options[track_index];

    // Pick a second track different from first (local variable, not stored in struct)
    const char* next_track = NULL;
    for (int attempts = 0; attempts < 10; attempts++) {
        int second_index = safe_rng_range(&world_rng, TRACK_COUNT);
        if (strcmp(track_options[second_index], first_track) != 0) {
            next_track = track_options[second_index];
            break;
        }
    }
    if (!next_track) next_track = first_track;

    copy_track_name(music->current_track, sizeof(music->current_track), first_track);

    int loops = safe_rng_range(&world_rng, 4);
    music->loops_remaining = (loops > 0) ? loops : 1;
    music->music_active = true;

    printf("🎼 Init: Current track = '%s', Next candidate = '%s', Loops = %d\n",
           music->current_track, next_track, music->loops_remaining);

    g_music_state = music;
    Mix_HookMusicFinished(on_music_finished);

    if (!Mix_PlayingMusic()) {
        play_music(music->current_track);
    }
}

// 🛑 Deactivate music system safely (call on game over or before destroying GameState)
void deactivate_music_system(void) {
    // Unhook callback first to prevent firing while halting
    Mix_HookMusicFinished(NULL);

    // Halt playback
    Mix_HaltMusic();

    // Clear pointer and flag
    if (g_music_state) {
        g_music_state->music_active = false;
    }
    g_music_state = NULL;
}

// NOTE: not used atm.
// ♻️ Reactivate music system with a given state (optional helper if you re-enter main game)
void reactivate_music_system(MusicState* music) {
    if (!music) return;

    g_music_state = music;
    music->music_active = true;
    Mix_HookMusicFinished(on_music_finished);
}

