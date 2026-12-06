
// metzler_map_format.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_map_format.h"
#include "metzler_bsp.h"
#include "metzler_geometry.h"
#include "metzler_map_loader.h"
#include "metzler_render_world.h"
#include "metzler_world.h"
#include "metzler_player.h"
#include <stdio.h>
#include <string.h>

static bool starts_with(const char* s, const char* prefix)
{
    return strncmp(s, prefix, strlen(prefix)) == 0;
}

bool Map_SaveTxt(const char* path)
{
    FILE* f = fopen(path, "w");
    if (!f) return false;

    fprintf(f, "[sectors]\n");
    fprintf(f, "# id floor_z ceil_z light tag is_door\n");
    for (int i = 0; i < num_sectors; i++) {
        Sector* s = &sectors[i];
        fprintf(f, "%d %f %f %d %d %d\n",
                i, (double)s->floor_z, (double)s->ceil_z,
                s->light_level, s->tag,
                s->is_door ? 1 : 0);
    }

    fprintf(f, "\n[sidedefs]\n");
    fprintf(f, "# id sector tex_mid x_off y_off\n");
    for (int i = 0; i < num_sidedefs; i++) {
        Sidedef* sd = &sidedefs[i];
        int sec_idx = (int)(sd->sector ? (sd->sector - sectors) : -1);
        fprintf(f, "%d %d %d %f %f\n",
                i, sec_idx, sd->tex_id_mid,
                (double)sd->x_offset, (double)sd->y_offset);
    }

    fprintf(f, "\n[linedefs]\n");
    fprintf(f, "# id x1 y1 x2 y2 front_sd back_sd flags special tag\n");
    for (int i = 0; i < num_linedefs; i++) {
        Linedef* ld = &linedefs[i];
        int front_sd = ld->front ? (int)(ld->front - sidedefs) : -1;
        int back_sd  = ld->back  ? (int)(ld->back  - sidedefs) : -1;
        fprintf(f, "%d %f %f %f %f %d %d %u %d %d\n",
                i,
                (double)ld->v1.x, (double)ld->v1.y,
                (double)ld->v2.x, (double)ld->v2.y,
                front_sd, back_sd,
                ld->flags, ld->special, ld->tag);
    }

    // TODO: actors, player, etc.

    fclose(f);
    return true;
}

bool Map_LoadTxt(const char* path)
{
    FILE* f = fopen(path, "r");
    if (!f) return false;

    World_Init();

    char line[512];
    enum { SEC_NONE, SEC_SECTORS, SEC_SIDEDEFS, SEC_LINEDEFS, SEC_ACTORS, SEC_PLAYER } sec = SEC_NONE;

    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n')
            continue;

        if (starts_with(line, "[sectors]"))   { sec = SEC_SECTORS;   continue; }
        if (starts_with(line, "[sidedefs]"))  { sec = SEC_SIDEDEFS;  continue; }
        if (starts_with(line, "[linedefs]"))  { sec = SEC_LINEDEFS;  continue; }
        if (starts_with(line, "[actors]"))    { sec = SEC_ACTORS;    continue; }
        if (starts_with(line, "[player]"))    { sec = SEC_PLAYER;    continue; }

        switch (sec) {
            case SEC_SECTORS: {
                int id, light, tag, is_door;
                float floor_z, ceil_z;
                if (sscanf(line, "%d %f %f %d %d %d",
                    &id, &floor_z, &ceil_z, &light, &tag, &is_door) == 6) {
                    if (id >= 0 && id < MAX_SECTORS) {
                        Sector* s = &sectors[id];
                        s->floor_z = floor_z;
                        s->ceil_z  = ceil_z;
                        s->light_level = light;
                        s->tag = tag;
                        s->is_door = (is_door != 0);
                        if (id >= num_sectors) num_sectors = id + 1;
                    }
                    }
            } break;

            case SEC_SIDEDEFS: {
                int id, sec_idx, tex_mid;
                float x_off, y_off;
                if (sscanf(line, "%d %d %d %f %f",
                    &id, &sec_idx, &tex_mid, &x_off, &y_off) == 5) {
                    if (id >= 0 && id < MAX_SIDEDEFS) {
                        Sidedef* sd = &sidedefs[id];
                        sd->sector = (sec_idx >= 0 && sec_idx < MAX_SECTORS) ? &sectors[sec_idx] : NULL;
                        sd->tex_id_mid = tex_mid;
                        sd->x_offset = x_off;
                        sd->y_offset = y_off;
                        if (id >= num_sidedefs) num_sidedefs = id + 1;
                    }
                    }
            } break;

            case SEC_LINEDEFS: {
                int id, front_sd, back_sd;
                unsigned int flags;
                int special, tag;
                float x1, y1, x2, y2;
                if (sscanf(line, "%d %f %f %f %f %d %d %u %d %d",
                    &id, &x1, &y1, &x2, &y2,
                    &front_sd, &back_sd, &flags, &special, &tag) == 10) {
                    if (id >= 0 && id < MAX_LINEDEFS) {
                        Linedef* ld = &linedefs[id];
                        ld->v1.x = x1; ld->v1.y = y1;
                        ld->v2.x = x2; ld->v2.y = y2;
                        ld->front = (front_sd >= 0 && front_sd < MAX_SIDEDEFS) ? &sidedefs[front_sd] : NULL;
                        ld->back  = (back_sd  >= 0 && back_sd  < MAX_SIDEDEFS) ? &sidedefs[back_sd]  : NULL;
                        ld->flags   = flags;
                        ld->special = special;
                        ld->tag     = tag;
                        if (id >= num_linedefs) num_linedefs = id + 1;
                    }
                    }
            } break;

            case SEC_ACTORS:
                // TODO: parse actors
                break;

            case SEC_PLAYER: {
                char key[32];
                float val;
                if (sscanf(line, "%31s %f", key, &val) == 2) {
                    if (strcmp(key, "x") == 0)      player.pos.x = val;
                    else if (strcmp(key, "y") == 0) player.pos.y = val;
                    else if (strcmp(key, "z") == 0) player.pos.z = val;
                    else if (strcmp(key, "angle") == 0) player.angle = val;
                }
            } break;

            default: break;
        }
    }

    fclose(f);

    // After loading, build BSP + geometry
    BSP_Build();
    BSP_AssignSubsectorSectors();
    for (int i = 0; i < num_subsectors; i++) {
        Geometry_BuildForSubsector(&subsectors[i]);
        RenderWorld_UploadSubsector(&subsectors[i]);
    }

    return true;
}
