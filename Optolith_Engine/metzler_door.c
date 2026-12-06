
// metzler_door.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <math.h>
#include <stdlib.h>

#include "metzler_door.h"
#include "metzler_thinkers.h"
#include "metzler_sound_events.h"
#include "metzler_world.h"

// Door thinker data
typedef struct {
    Sector* sector;
    float speed;
    float target;   // 0 = closed, 1 = open
} DoorThinkerData;


// Door thinker function
static void DoorThinker(void* ptr, float dt)
{
    DoorThinkerData* d = (DoorThinkerData*)ptr;
    Sector* s = d->sector;

    float p = s->door_progress;

    // Move toward target
    if (p < d->target)
    {
        p += d->speed * dt;
        if (p > d->target) p = d->target;
    }
    else if (p > d->target)
    {
        p -= d->speed * dt;
        if (p < d->target) p = d->target;
    }

    s->door_progress = p;

    // Update ceiling height (door height = 4 units)
    float door_height = 4.0f;
    s->ceil_z = s->floor_z + door_height * p;

    // Stop thinker when done
    if (fabsf(p - d->target) < 0.0001f)
    {
        // Thinker is finished — but your thinker system
        // does not support removal yet.
        // TODO: add Thinkers_Remove() if needed.
    }
}

// Helper: start a door thinker
static void start_door_thinker(Sector* s, float target)
{
    DoorThinkerData* d = malloc(sizeof(DoorThinkerData));
    if (!d)
        return; // out of memory, silently fail for now

    d->sector = s;
    d->speed  = 1.0f;
    d->target = target;

    Thinkers_Add(DoorThinker, d);
}

// Public API
void Door_OpenByTag(int tag)
{
    for (int i = 0; i < num_sectors; i++)
    {
        Sector* s = &sectors[i];
        if (s->tag == tag && s->is_door)
        {
            start_door_thinker(s, 1.0f);
            SoundEvents_Play(SND_DOOR_OPEN);
        }
    }
}

void Door_CloseByTag(int tag)
{
    for (int i = 0; i < num_sectors; i++)
    {
        Sector* s = &sectors[i];
        if (s->tag == tag && s->is_door)
        {
            start_door_thinker(s, 0.0f);
            SoundEvents_Play(SND_DOOR_CLOSE);
        }
    }
}

void Door_ToggleByTag(int tag)
{
    for (int i = 0; i < num_sectors; i++)
    {
        Sector* s = &sectors[i];
        if (s->tag == tag && s->is_door)
        {
            float target = (s->door_progress < 0.5f) ? 1.0f : 0.0f;
            start_door_thinker(s, target);
        }
    }
}
