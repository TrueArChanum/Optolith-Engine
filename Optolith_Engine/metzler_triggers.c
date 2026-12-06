
// metzler_triggers.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_triggers.h"
#include "metzler_world.h"
#include "metzler_player.h"
#include "metzler_door.h"
#include "metzler_sound_events.h"

// Helper: check if player crossed a linedef
static int player_crossed_linedef(const Linedef* ld)
{
    // Player position
    float px = player.pos.x;
    float pz = player.pos.z;

    // Line endpoints
    float x1 = ld->v1.x;
    float z1 = ld->v1.y;
    float x2 = ld->v2.x;
    float z2 = ld->v2.y;

    // Compute which side of the line the player is on
    float side = (x2 - x1) * (pz - z1) - (z2 - z1) * (px - x1);

    // If side < 0 → player is on the "front" side
    // If side > 0 → player is on the "back" side

    (void)side; // TODO

    // TODO: store previous player side per linedef
    // For now, always return false
    return 0;
}

// Dispatch linedef special
static void trigger_linedef(const Linedef* ld)
{
    switch (ld->special)
    {
        case 0:
            // No-op
            break;

        case 1:
            // Example: open door with matching tag
            Door_OpenByTag(ld->tag);
            SoundEvents_Play(SND_DOOR_OPEN);
            break;

        case 2:
            // Example: close door
            Door_CloseByTag(ld->tag);
            SoundEvents_Play(SND_DOOR_CLOSE);
            break;

        case 3:
            // Example: toggle door
            Door_ToggleByTag(ld->tag);
            break;

            // Add more specials here...

        default:
            break;
    }
}

// Process all triggers
void Triggers_Process(void)
{
    // Walk-over triggers
    for (int i = 0; i < num_linedefs; i++)
    {
        Linedef* ld = &linedefs[i];

        if (ld->special == 0)
            continue;

        if (player_crossed_linedef(ld))
            trigger_linedef(ld);
    }

    // TODO:
    // - Use-action triggers (player presses "E")
    // - Sector enter/leave triggers
    // - Switches
    // - Teleporters
}
