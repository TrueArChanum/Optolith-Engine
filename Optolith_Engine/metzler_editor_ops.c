
// metzler_editor_ops.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_ops.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor_topology.h"
#include "metzler_world.h"
#include "metzler_editor.h"
#include "metzler_actors.h"

static const float VERT_EPS = 0.0001f;

static bool vec2_equal_eps(Vec2 a, Vec2 b, float eps)
{
    return fabsf(a.x - b.x) < eps &&
    fabsf(a.y - b.y) < eps;
}

int EditorOps_AddVertex(Vec2 pos)
{
    int count = World_GetNumVertices();
    if (count >= MAX_VERTICES)
        return -1;

    // Add dummy zero-length linedef to force vertex creation
    linedefs[num_linedefs].v1 = pos;
    linedefs[num_linedefs].v2 = pos;
    linedefs[num_linedefs].front = NULL;
    linedefs[num_linedefs].back  = NULL;

    num_linedefs++;

    World_RebuildVertexList();
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    const Vec2* verts = World_GetVertices();
    for (int i = 0; i < World_GetNumVertices(); i++) {
        if (vec2_equal_eps(verts[i], pos, 0.0001f))
            return i;
    }

    return -1;
}

int EditorOps_AddLinedef(Vec2 v1, Vec2 v2, int front_sd, int back_sd)
{
    (void)front_sd;
    (void)back_sd;

    if (num_linedefs >= MAX_LINEDEFS)
        return -1;

    Linedef* ld = &linedefs[num_linedefs];

    ld->v1 = v1;
    ld->v2 = v2;

    // Editor-created linedefs start with NO sidedefs.
    // Sector reconstruction will fill these in.
    ld->front = NULL;
    ld->back  = NULL;

    ld->flags        = 0;
    ld->special      = 0;
    ld->tag          = 0;
    ld->blocks_shots = false;

    int index = num_linedefs;
    num_linedefs++;

    World_RebuildVertexList();
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    g_editor_dirty = true;
    return index;
}

void EditorOps_MoveVertex(int index, Vec2 new_pos)
{
    int vcount = World_GetNumVertices();
    const Vec2* verts = World_GetVertices();

    if (index < 0 || index >= vcount || verts == NULL)
        return;

    Vec2 old_pos = verts[index];

    // 1) Pre‑check: would this move create any zero‑length linedefs?
    const int ld_count = World_GetNumLinedefs();
    const Linedef* lds = World_GetLinedefs();

    for (int i = 0; i < ld_count; ++i) {
        const Linedef* ld = &lds[i];

        bool uses_v1 = vec2_equal_eps(ld->v1, old_pos, VERT_EPS);
        bool uses_v2 = vec2_equal_eps(ld->v2, old_pos, VERT_EPS);

        if (!uses_v1 && !uses_v2)
            continue;

        Vec2 other = uses_v1 ? ld->v2 : ld->v1;

        float dx = other.x - new_pos.x;
        float dy = other.y - new_pos.y;
        float dist = sqrtf(dx*dx + dy*dy);

        if (dist < VERT_EPS) {
            printf("EditorOps_MoveVertex: move blocked (would create zero‑length linedef %d)\n", i);
            return;
        }
    }

    // 2) Apply move: update all linedefs that reference this vertex position
    for (int i = 0; i < ld_count; ++i) {
        Linedef* ld = &linedefs[i];

        if (vec2_equal_eps(ld->v1, old_pos, VERT_EPS)) {
            ld->v1 = new_pos;
        }
        if (vec2_equal_eps(ld->v2, old_pos, VERT_EPS)) {
            ld->v2 = new_pos;
        }
    }

    // 3) Rebuild the global vertex list from updated linedefs
    World_RebuildVertexList();
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    // 4) Mark world dirty so BSP/geometry get rebuilt
    g_editor_dirty = true;
}

void EditorOps_SetSectorHeights(int sector, float floor_z, float ceil_z)
{
    if (sector < 0 || sector >= num_sectors)
        return;

    sectors[sector].floor_z = floor_z;
    sectors[sector].ceil_z  = ceil_z;

    g_editor_dirty = true;
}

void EditorOps_SetSectorLight(int sector, int light)
{
    if (sector < 0 || sector >= num_sectors)
        return;

    sectors[sector].light_level = light;
    g_editor_dirty = true;
}

void EditorOps_SetSidedefTexture(int sidedef, int tex_id_mid)
{
    if (sidedef < 0 || sidedef >= num_sidedefs)
        return;

    sidedefs[sidedef].tex_id_mid = tex_id_mid;
    g_editor_dirty = true;
}

void EditorOps_AddActor(Vec3 pos, int kind)
{
    // Example: spawn an Imp
    (void)kind;
    Actor_SpawnEnemy(pos.x, pos.z, pos.y, ENEMY_IMP);
    g_editor_dirty = true; // if geometry/lighting depends on actors
}

int EditorOps_CreateSector(void)
{
    if (num_sectors >= MAX_SECTORS)
        return -1;

    int id = num_sectors++;

    Sector* s = &sectors[id];
    s->floor_z = 0;
    s->ceil_z  = 4;
    s->light_level = 255;
    s->tag = 0;
    s->is_door = false;
    s->door_progress = 0;

    return id;
}

int EditorOps_GetSectorIndex(const Sector* s)
{
    if (!s) return -1;
    for (int i = 0; i < num_sectors; ++i) {
        if (&sectors[i] == s)
            return i;
    }
    return -1;
}

int EditorOps_GetFrontSectorIndex(const Linedef* ld)
{
    return ld && ld->front ? EditorOps_GetSectorIndex(ld->front->sector) : -1;
}

int EditorOps_GetBackSectorIndex(const Linedef* ld)
{
    return ld && ld->back ? EditorOps_GetSectorIndex(ld->back->sector) : -1;
}

void EditorOps_CopySectorProps(int dst, int src)
{
    if (dst < 0 || dst >= num_sectors) return;
    if (src < 0 || src >= num_sectors) return;

    sectors[dst].floor_z     = sectors[src].floor_z;
    sectors[dst].ceil_z      = sectors[src].ceil_z;
    sectors[dst].light_level = sectors[src].light_level;
    sectors[dst].tag         = sectors[src].tag;
    sectors[dst].is_door     = sectors[src].is_door;
    sectors[dst].door_progress = sectors[src].door_progress;
}

// --- Assign front / back sector on a linedef ---

void EditorOps_AssignLinedefFrontSector(int linedef_index, int sector_index)
{
    if (linedef_index < 0 || linedef_index >= num_linedefs) return;
    if (sector_index < 0 || sector_index >= num_sectors)   return;

    Linedef* ld = &linedefs[linedef_index];

    if (!ld->front) {
        if (num_sidedefs >= MAX_SIDEDEFS) return;
        int sd = num_sidedefs++;
        ld->front = &sidedefs[sd];

        sidedefs[sd].sector      = &sectors[sector_index];
        sidedefs[sd].tex_id_mid  = 0;
        sidedefs[sd].tex_id_upper = -1;
        sidedefs[sd].tex_id_lower = -1;
        sidedefs[sd].x_offset    = 0;
        sidedefs[sd].y_offset    = 0;
    } else {
        ld->front->sector = &sectors[sector_index];
    }
}

void EditorOps_AssignLinedefBackSector(int linedef_index, int sector_index)
{
    if (linedef_index < 0 || linedef_index >= num_linedefs) return;
    if (sector_index < 0 || sector_index >= num_sectors)   return;

    Linedef* ld = &linedefs[linedef_index];

    if (!ld->back) {
        if (num_sidedefs >= MAX_SIDEDEFS) return;
        int sd = num_sidedefs++;
        ld->back = &sidedefs[sd];

        sidedefs[sd].sector      = &sectors[sector_index];
        sidedefs[sd].tex_id_mid  = 0;
        sidedefs[sd].tex_id_upper = -1;
        sidedefs[sd].tex_id_lower = -1;
        sidedefs[sd].x_offset    = 0;
        sidedefs[sd].y_offset    = 0;
    } else {
        ld->back->sector = &sectors[sector_index];
    }
}

// Delete Stuff

void EditorOps_DeleteLinedef(int index)
{
    if (index < 0 || index >= num_linedefs)
        return;

    // Shift array down
    for (int i = index; i < num_linedefs - 1; i++) {
        linedefs[i] = linedefs[i + 1];
    }

    num_linedefs--;

    // Rebuild world
    World_RebuildVertexList();
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    g_editor_dirty = true;
}

void EditorOps_DeleteVertex(int vindex)
{
    int vcount = World_GetNumVertices();
    const Vec2* verts = World_GetVertices();

    if (vindex < 0 || vindex >= vcount)
        return;

    Vec2 pos = verts[vindex];

    // Remove all linedefs that use this vertex
    for (int i = 0; i < num_linedefs; ) {
        Linedef* ld = &linedefs[i];

        bool uses_v1 = vec2_equal_eps(ld->v1, pos, VERT_EPS);
        bool uses_v2 = vec2_equal_eps(ld->v2, pos, VERT_EPS);

        if (uses_v1 || uses_v2) {
            // delete linedef i
            for (int j = i; j < num_linedefs - 1; j++)
                linedefs[j] = linedefs[j + 1];

            num_linedefs--;
            continue; // do NOT increment i
        }

        i++;
    }

    // Rebuild world
    World_RebuildVertexList();
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();

    g_editor_dirty = true;
}

void EditorOps_DeleteActor(int index)
{
    if (index < 0 || index >= num_actors)
        return;

    for (int i = index; i < num_actors - 1; i++) {
        actors[i] = actors[i + 1];
    }

    num_actors--;
}
