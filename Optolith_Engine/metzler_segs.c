
// metzler_segs.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_segs.h"
#include "metzler_world.h"

#include <math.h>

// Use global world arrays
extern Linedef linedefs[];
extern int     num_linedefs;

int SegBuilder_BuildFromLinedefs(Seg* out_segs, int max_segs)
{
    int count = 0;

    for (int i = 0; i < num_linedefs; i++)
    {
        Linedef* ld = &linedefs[i];

        // Need at least a front sidedef
        if (!ld->front)
            continue;

        // FRONT SIDE SEG
        if (count >= max_segs)
            break;

        Seg* s = &out_segs[count++];

        s->v1 = ld->v1;
        s->v2 = ld->v2;

        s->sidedef = ld->front;
        s->linedef = ld;

        s->front_sector = ld->front->sector;
        s->back_sector  = ld->back ? ld->back->sector : NULL;

        s->is_two_sided = (ld->back != NULL);
        s->is_solid     = (ld->back == NULL); // one-sided = solid

        float dx = s->v2.x - s->v1.x;
        float dy = s->v2.y - s->v1.y;
        s->length = sqrtf(dx*dx + dy*dy);

        // BACK SIDE SEG (for two-sided linedefs)
        if (ld->back && count < max_segs)
        {
            Seg* r = &out_segs[count++];

            // reversed geometry
            r->v1 = ld->v2;
            r->v2 = ld->v1;

            r->sidedef = ld->back;
            r->linedef = ld;

            r->front_sector = ld->back->sector;
            r->back_sector  = ld->front->sector;

            r->is_two_sided = true;
            r->is_solid     = false; // portal, not solid

            float rdx = r->v2.x - r->v1.x;
            float rdy = r->v2.y - r->v1.y;
            r->length = sqrtf(rdx*rdx + rdy*rdy);
        }
    }

    return count;
}
