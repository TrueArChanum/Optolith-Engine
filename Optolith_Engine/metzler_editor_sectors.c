
// metzler_editor_sectors.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_sectors.h"
#include <stdio.h>

static EdSector g_ed_sectors[256];
static int      g_ed_sector_count = 0;

void EditorSectors_Rebuild(void)
{
    printf("EditorSectors_Rebuild...\n");

    g_ed_sector_count = 0;

    // 1) Get loops from topology
    EdLoop loops[128];
    int loop_count = EditorTopo_BuildLoops(loops, 128);

    printf("  Found %d loops\n", loop_count);

    // 2) Convert each loop into an editor-sector
    for (int i = 0; i < loop_count; i++) {
        if (g_ed_sector_count >= 256)
            break;

        g_ed_sectors[g_ed_sector_count].loop = loops[i];
        g_ed_sectors[g_ed_sector_count].sector_id = -1; // not mapped yet
        g_ed_sector_count++;
    }

    printf("  Built %d editor sectors\n", g_ed_sector_count);
}

int EditorSectors_GetCount(void)
{
    return g_ed_sector_count;
}

const EdSector* EditorSectors_GetAll(void)
{
    return g_ed_sectors;
}


