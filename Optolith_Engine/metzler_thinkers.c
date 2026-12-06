
// metzler_thinkers.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <stdlib.h>
#include "metzler_thinkers.h"

// Thinker node
typedef struct Thinker {
    void (*func)(void* data, float dt);
    void* data;
    struct Thinker* next;
} Thinker;

static Thinker* g_thinkers = NULL;

// Init
void Thinkers_Init(void)
{
    g_thinkers = NULL;
}

// Add thinker
void Thinkers_Add(void (*func)(void* data, float dt), void* data)
{
    Thinker* t = malloc(sizeof(Thinker));
    if (!t)
        return;

    t->func = func;
    t->data = data;
    t->next = g_thinkers;
    g_thinkers = t;
}

// Update all thinkers
void Thinkers_Update(float dt)
{
    for (Thinker* t = g_thinkers; t; t = t->next)
        t->func(t->data, dt);
}

void Thinkers_Remove(Thinker* t); // TODO

/*
#write thinkers like:

typedef struct {
    Sector* sector;
    float speed;
    float target;
} DoorThinkerData;

void DoorThinker(void* ptr, float dt)
{
    DoorThinkerData* d = ptr;

    if (d->sector->door_progress < d->target) {
        d->sector->door_progress += d->speed * dt;

        if (d->sector->door_progress > d->target)
            d->sector->door_progress = d->target;

        d->sector->ceil_z = d->sector->floor_z + 4.0f * d->sector->door_progress;
    }
}

#And add it like:

DoorThinkerData* d = malloc(sizeof(DoorThinkerData));
d->sector = &sectors[3];
d->speed = 1.0f;
d->target = 1.0f;

Thinkers_Add(DoorThinker, d);
*/

