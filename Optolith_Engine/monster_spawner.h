
//  monster_spawner.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef MONSTER_SPAWNER_H
#define MONSTER_SPAWNER_H

#include "game_state.h"
#include "types.h"

enum { MAX_SPAWN_TASKS = 8 };

typedef struct {
    int chunk_x;
    int chunk_y;
    int monsters_remaining;
    MonsterType type;
} MonsterSpawnTask;

extern MonsterSpawnTask spawn_queue[MAX_SPAWN_TASKS];
extern int spawn_queue_count;

void enqueue_monster_spawn(int chunk_x, int chunk_y, int count, MonsterType type);
void process_monster_spawns(GameState* state, bool (*is_passable_cb)(int, int));

void cleanup_monsters_in_distant_chunks(GameState* state, int center_cx, int center_cy);

void spawn_boulders_in_chunk_area(GameState* state,
                                  int chunk_x,
                                  int chunk_y,
                                  bool (*is_passable_cb)(int tx, int ty));

void cleanup_boulders_in_distant_chunks(GameState* state, int center_cx, int center_cy);

void cleanup_loot_in_distant_chunks(GameState* state, int center_cx, int center_cy);

void cleanup_defeated_enemies(GameState* state);

#endif
