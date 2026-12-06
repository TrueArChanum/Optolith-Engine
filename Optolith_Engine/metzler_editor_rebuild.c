
// metzler_editor_rebuild.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_rebuild.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor_topology.h"
#include "metzler_map_loader.h"
#include "metzler_player.h"
#include "metzler_world.h"
#include "metzler_bsp.h"
#include "metzler_geometry.h"
#include "metzler_render_world.h"
#include "metzler_actors.h"

void EditorRebuild_World(void)
{
    BSP_Free();

    // Rebuild vertices from current linedefs
    World_RebuildVertexList();

    // Normalize geometry
    World_SplitLinedefsAtVertices();
    World_RebuildVertexList();

    // Rebuild editor topology + sectors
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    // BSP + geometry
    BSP_Build();
    BSP_AssignSubsectorSectors();

    for (int i = 0; i < num_subsectors; i++) {
        Geometry_BuildForSubsector(&subsectors[i]);
        RenderWorld_UploadSubsector(&subsectors[i]);
    }

    // Retag actors
    for (int i = 0; i < num_actors; i++) {
        Actor* a = &actors[i];
        int ss = BSP_PointInSubsector(a->pos.x, a->pos.z);
        a->subsector_id = ss;
    }

    int pss = BSP_PointInSubsector(player.pos.x, player.pos.z);
    player.subsector_id = pss;
}
