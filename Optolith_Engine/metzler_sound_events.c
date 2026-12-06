
// metzler_sound_events.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "SDL.h"   // for play_sound()
#include "metzler_sound_events.h"

// Simple event queue
#define MAX_SOUND_EVENTS 64

static int g_event_queue[MAX_SOUND_EVENTS];
static int g_event_count = 0;

static const char* g_sound_names[SND_MAX] = {
    "pistol_fire",
    "enemy_hit",
    "player_hurt",
    "door_open",
    "door_close",
    "rolling_boulder",   // SND_ROLL    TODO add proper sounds!
    "crit",              // SND_FUMBLE
    "footsteps",
    "slash_sound",       // SND_MELEE_SWING TODO add proper sounds!  SND_MELEE_MISS
    "miss"               //SND_MELEE_MISS
};

// Queue a sound event
void SoundEvents_Play(int id)
{
    if (id < 0 || id >= SND_MAX)
        return;

    if (g_event_count >= MAX_SOUND_EVENTS)
        return;

    g_event_queue[g_event_count++] = id;
}

void SoundEvents_Update(void)
{
    for (int i = 0; i < g_event_count; i++)
    {
        int id = g_event_queue[i];
        play_sound(g_sound_names[id]);   // your engine’s sound system
    }

    g_event_count = 0;
}
