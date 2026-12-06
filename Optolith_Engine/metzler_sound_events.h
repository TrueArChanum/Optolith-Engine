
// metzler_sound_events.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

// Play a sound by ID (queued)
void SoundEvents_Play(int id);

// Update sound system (flush queue, play sounds)
void SoundEvents_Update(void);

// Sound IDs (expand as needed)
enum {
    SND_PISTOL_FIRE = 0,
    SND_ENEMY_HIT,
    SND_PLAYER_HURT,
    SND_DOOR_OPEN,
    SND_DOOR_CLOSE,
    SND_ROLL,
    SND_FUMBLE,     // for Roll
    SND_FOOTSTEP,
    SND_MELEE_SWING,
    SND_MELEE_MISS,
    SND_MAX
};
