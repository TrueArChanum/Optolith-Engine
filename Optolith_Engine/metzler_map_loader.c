
// metzler_map_loader.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
TODO
add a door between rooms
add a window
add height differences (stairs)
*/

#include <stdio.h>

#include "metzler_map_loader.h"
#include "metzler_actors.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor_topology.h"
#include "metzler_world.h"
#include "metzler_geometry.h"
#include "metzler_render_world.h"
#include "metzler_player.h"
#include "metzler_bsp.h"

static inline Linedef MakeLine(Vec2 v1, Vec2 v2, Sidedef* front, Sidedef* back)
{
    Linedef L = {0};

    L.v1    = v1;
    L.v2    = v2;
    L.front = front;
    L.back  = back;
    L.flags = 0;

    return L;
}

static void build_test_map(void)
{
    World_Init();

    // 1) SECTORS
    num_sectors = 6; // + Corridor2

    // Room A
    sectors[0].floor_z = -2;
    sectors[0].ceil_z  = 4;
    sectors[0].light_level = 255;

    // Corridor (to B)
    sectors[1].floor_z = -1;
    sectors[1].ceil_z  = 4;
    sectors[1].light_level = 90;

    // Room B
    sectors[2].floor_z = 0;
    sectors[2].ceil_z  = 5;
    sectors[2].light_level = 180;

    // Room C
    sectors[3].floor_z = 1;
    sectors[3].ceil_z  = 7;
    sectors[3].light_level = 220;

    // Room D (trap)
    sectors[4].floor_z = -4;
    sectors[4].ceil_z  = 2;
    sectors[4].light_level = 50;

    // Corridor 2 (long corridor attached to Room A on the opposite side)
    sectors[5].floor_z = -1;  // same as first corridor
    sectors[5].ceil_z  = 4;
    sectors[5].light_level = 90;

    // 2) VERTICES
    Vec2 A1 = (Vec2){ -20, -10 };
    Vec2 A2 = (Vec2){   0, -10 };
    Vec2 A3 = (Vec2){   0,  10 };
    Vec2 A4 = (Vec2){ -20,  10 };

    Vec2 C1 = (Vec2){   0,  -4 };
    Vec2 C2 = (Vec2){   6,  -4 };
    Vec2 C3 = (Vec2){   6,   4 };
    Vec2 C4 = (Vec2){   0,   4 };

    Vec2 B1 = (Vec2){   6, -10 };
    Vec2 B2 = (Vec2){  26, -10 };
    Vec2 B3 = (Vec2){  26,  10 };
    Vec2 B4 = (Vec2){   6,  10 };

    Vec2 RC1 = (Vec2){ 26, -6 };
    Vec2 RC2 = (Vec2){ 42, -8 };
    Vec2 RC3 = (Vec2){ 42,  8 };
    Vec2 RC4 = (Vec2){ 26,  6 };

    Vec2 RD1 = (Vec2){ 10, 10 };
    Vec2 RD2 = (Vec2){ 22, 10 };
    Vec2 RD3 = (Vec2){ 22, 22 };
    Vec2 RD4 = (Vec2){ 10, 22 };

    // Corridor 2 vertices (left of Room A, small doorway in A's left wall)
    Vec2 E1 = (Vec2){ -20, -2 };  // doorway bottom in A's left wall
    Vec2 E2 = (Vec2){ -40, -2 };  // far end of corridor
    Vec2 E3 = (Vec2){ -40,  2 };
    Vec2 E4 = (Vec2){ -20,  2 };  // doorway top in A's left wall

    // 3) SIDEDEFS
    num_sidedefs = 36;

    for (int i = 0; i < num_sidedefs; i++) {
        sidedefs[i].tex_id_upper = -1;
        sidedefs[i].tex_id_lower = -1;
        sidedefs[i].tex_id_mid   = 0;
        sidedefs[i].x_offset = 0;
        sidedefs[i].y_offset = 0;
    }

    // Room A
    sidedefs[0].sector = &sectors[0];
    sidedefs[1].sector = &sectors[0];
    sidedefs[2].sector = &sectors[0]; // A side of A<->Corridor
    sidedefs[3].sector = &sectors[0];
    sidedefs[4].sector = &sectors[0];
    sidedefs[5].sector = &sectors[0];

    // Corridor (to B)
    sidedefs[6].sector = &sectors[1];
    sidedefs[7].sector = &sectors[1]; // corridor side of Corridor<->B
    sidedefs[8].sector = &sectors[1];
    sidedefs[9].sector = &sectors[1]; // corridor side of A<->Corridor

    // Room B
    sidedefs[10].sector = &sectors[2];
    sidedefs[11].sector = &sectors[2];
    sidedefs[12].sector = &sectors[2];
    sidedefs[13].sector = &sectors[2]; // north wall texture
    sidedefs[14].sector = &sectors[2];
    sidedefs[15].sector = &sectors[2];

    sidedefs[16].sector = &sectors[2]; // B side of B<->C
    sidedefs[17].sector = &sectors[2]; // B side of B<->D

    sidedefs[26].sector = &sectors[2]; // B side of Corridor<->B

    // Room C
    sidedefs[18].sector = &sectors[3];
    sidedefs[19].sector = &sectors[3];
    sidedefs[20].sector = &sectors[3];
    sidedefs[21].sector = &sectors[3]; // C side of B<->C

    // Room D BUG? with one wall?
    sidedefs[22].sector = &sectors[4];
    sidedefs[23].sector = &sectors[4];
    sidedefs[24].sector = &sectors[4];
    sidedefs[25].sector = &sectors[4];
    sidedefs[27].sector = &sectors[4]; // D side of B<->D

    // Corridor 2
    sidedefs[28].sector = &sectors[5];
    sidedefs[29].sector = &sectors[5];
    sidedefs[30].sector = &sectors[5];
    sidedefs[31].sector = &sectors[5];

    // A <-> Corridor 2 portal sidedefs
    sidedefs[32].sector = &sectors[0]; // A side
    sidedefs[33].sector = &sectors[5]; // Corridor 2 side

    // 4) PORTAL TEXTURES

    // A <-> Corridor (to B)
    sidedefs[2].tex_id_mid   = -1;
    sidedefs[2].tex_id_lower = 0;
    sidedefs[9].tex_id_mid   = -1;

    // Corridor <-> B
    sidedefs[7].tex_id_mid   = -1;
    sidedefs[7].tex_id_lower = 0;
    sidedefs[26].tex_id_mid  = -1;
    sidedefs[26].tex_id_upper = 0;

    // B <-> C
    sidedefs[16].tex_id_mid   = -1;
    sidedefs[16].tex_id_lower = 0;
    sidedefs[21].tex_id_mid   = -1;
    sidedefs[21].tex_id_upper = 0;

    // B <-> D
    sidedefs[17].tex_id_mid   = -1;
    sidedefs[17].tex_id_lower = 0;
    sidedefs[27].tex_id_mid   = -1;
    sidedefs[27].tex_id_upper = 0;

    // A <-> Corridor 2
    sidedefs[32].tex_id_mid   = -1;
    sidedefs[32].tex_id_lower = 0;  // from A down to corridor2
    sidedefs[33].tex_id_mid   = -1;

    // 5) LINEDEFS
    num_linedefs = 31;

    // Room A
    linedefs[0]  = MakeLine(A1, A2, &sidedefs[0],  NULL);
    linedefs[1]  = MakeLine(A2, C1, &sidedefs[1],  NULL);
    linedefs[2]  = MakeLine(C4, A3, &sidedefs[3],  NULL);
    linedefs[3]  = MakeLine(A3, A4, &sidedefs[4],  NULL);

    // Left wall of A is now split: A4 -> E4 -> E1 -> A1
    linedefs[4]  = MakeLine(A4, E4, &sidedefs[5],   NULL);          // solid A wall (top part)
    linedefs[24] = MakeLine(E4, E1, &sidedefs[32],  &sidedefs[33]); // A <-> Corridor 2 portal
    linedefs[25] = MakeLine(E1, A1, &sidedefs[5],   NULL);          // solid A wall (bottom part)

    // A <-> Corridor (to B)
    linedefs[5]  = MakeLine(C1, C4, &sidedefs[2],  &sidedefs[9]);

    // Corridor (to B)
    linedefs[6]  = MakeLine(C1, C2, &sidedefs[6],  NULL);
    linedefs[7]  = MakeLine(C2, C3, &sidedefs[7],  &sidedefs[26]);
    linedefs[8]  = MakeLine(C3, C4, &sidedefs[8],  NULL);

    // Room B outer walls
    linedefs[9]  = MakeLine(B1, B2, &sidedefs[10], NULL);
    linedefs[10] = MakeLine(B2, RC1, &sidedefs[11], NULL);
    linedefs[11] = MakeLine(RC4, B3, &sidedefs[12], NULL);

    // *** FIXED NORTH WALL SPLIT ***
    linedefs[12] = MakeLine(B3, RD2, &sidedefs[13], NULL); // solid
    linedefs[23] = MakeLine(RD1, B4, &sidedefs[13], NULL); // solid

    linedefs[13] = MakeLine(B4, C3, &sidedefs[14], NULL);
    linedefs[14] = MakeLine(C2, B1, &sidedefs[15], NULL);

    // B <-> C
    linedefs[15] = MakeLine(RC1, RC4, &sidedefs[16], &sidedefs[21]);

    // B <-> D (portal)
    linedefs[16] = MakeLine(RD2, RD1, &sidedefs[17], &sidedefs[27]);

    // Room C
    linedefs[17] = MakeLine(RC1, RC2, &sidedefs[18], NULL);
    linedefs[18] = MakeLine(RC2, RC3, &sidedefs[19], NULL);
    linedefs[19] = MakeLine(RC3, RC4, &sidedefs[20], NULL);

    // Room D
    linedefs[20] = MakeLine(RD2, RD3, &sidedefs[23], NULL);
    linedefs[21] = MakeLine(RD3, RD4, &sidedefs[24], NULL);
    linedefs[22] = MakeLine(RD4, RD1, &sidedefs[25], NULL);

    // Corridor 2 outer walls (excluding shared portal edge E4–E1)
    linedefs[26] = MakeLine(E1, E2, &sidedefs[28], NULL);
    linedefs[27] = MakeLine(E2, E3, &sidedefs[29], NULL);
    linedefs[28] = MakeLine(E3, E4, &sidedefs[30], NULL);

    // 6) PLAYER START
    player.pos.x = -12;
    player.pos.z = 0;
    player.angle = 0;

    // 7) Actors
    Actor* imp  = Actor_SpawnEnemy(15, 0, 0, ENEMY_IMP);
    if (imp) imp->state = ENEMY_IDLE;
    Actor* impC = Actor_SpawnEnemy(34, 0, 2, ENEMY_IMP);
    if (impC) impC->state = ENEMY_IDLE;
    Actor* impD = Actor_SpawnEnemy(16, 16, -2.5f, ENEMY_IMP);
    if (impD) impD->state = ENEMY_IDLE;

    // Spawning 2 imps in Room D
    float RD_center_x = (RD1.x + RD2.x + RD3.x + RD4.x) * 0.25f;
    float RD_center_z = (RD1.y + RD2.y + RD3.y + RD4.y) * 0.25f;
    (void)RD_center_x;
    (void)RD_center_z;

    for (int i = 0; i < 2; i++)
    {
        float x = RD1.x + (rand() % (int)(RD2.x - RD1.x));
        float z = RD1.y + (rand() % (int)(RD4.y - RD1.y));

        Actor* imp2 = Actor_SpawnEnemy(x, z, sectors[4].floor_z + 0.1f, ENEMY_IMP);
        if (imp2) imp2->state = ENEMY_IDLE;
    }

    printf("Extended H-map loaded (clean portals + working Room D + Corridor2 from A).\n");
}

static Sector* pick_sector_for_subsector(Subsector* ss)
{
    Sector* best = NULL;
    int best_count = 0;

    for (int i = 0; i < ss->num_segs; i++) {
        Seg* s = &ss->segs[i];

        Sector* sec = s->front_sector;
        if (!sec) continue;

        int count = 0;
        for (int j = 0; j < ss->num_segs; j++) {
            Seg* t = &ss->segs[j];
            if (t->front_sector == sec)
                count++;
        }

        if (count > best_count) {
            best_count = count;
            best = sec;
        }
    }

    return best;
}

void BSP_AssignSubsectorSectors(void)
{
    for (int i = 0; i < num_subsectors; i++) {
        Subsector* ss = &subsectors[i];
        ss->sector = pick_sector_for_subsector(ss);

        // sectors is an array: Sector sectors[MAX_SECTORS];
        ptrdiff_t idx = (ss->sector ? (ss->sector - sectors) : -1);
        printf("subsector %d -> sector %td\n", i, idx);

    }
}

void Map_Load(const char* path)
{
    (void)path;

    BSP_Free();
    World_Init();

    build_test_map();

    // 1) Build initial vertex list (includes zero-length helper linedefs)
    World_RebuildVertexList();

    // 2) Split linedefs at all existing vertices
    World_SplitLinedefsAtVertices();

    // 3) Rebuild vertex list from the new linedefs
    World_RebuildVertexList();

    // 4) Rebuild editor topology + sectors
    EditorTopo_Rebuild();
    EditorSectors_Rebuild();
    Editor_DebugDumpLoops();

    // 5) BSP + subsector sectors
    BSP_Build();
    BSP_AssignSubsectorSectors();

    printf("num_subsectors = %d\n", num_subsectors);
    Debug_DumpSubsectors();

    int ss = BSP_PointInSubsector(player.pos.x, player.pos.z);
    printf("player start subsector = %d\n", ss);

    // 6) Geometry + upload
    for (int i = 0; i < num_subsectors; i++)
        Geometry_BuildForSubsector(&subsectors[i]);
    for (int i = 0; i < num_subsectors; i++)
        RenderWorld_UploadSubsector(&subsectors[i]);
}
