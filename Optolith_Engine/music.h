
//  music.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MUSIC_H
#define MUSIC_H

#include "game_state.h"

void initialize_music_system(MusicState* music);

Uint32 get_track_duration_ms(const char* track_name);

void deactivate_music_system(void);
void reactivate_music_system(MusicState* music);

#endif // MUSIC_H
