
// metzler_editor_sector_assign.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_sector_assign.h"
#include "metzler_editor_topology.h"
#include "metzler_world.h"
#include "metzler_editor_ops.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor.h"
#include <stdio.h>

// Compute centroid of a loop (in world space)
static Vec2 loop_centroid(const EdLoop* L)
{
    Vec2 c = (Vec2){0, 0};
    const Vec2* verts = World_GetVertices();

    if (L->num_vertices <= 0 || !verts) return c;

    for (int i = 0; i < L->num_vertices; ++i) {
        int vi = L->vertices[i];
        c.x += verts[vi].x;
        c.y += verts[vi].y;
    }
    c.x /= (float)L->num_vertices;
    c.y /= (float)L->num_vertices;
    return c;
}

static int guess_existing_sector_for_loop(const EdLoop* L, const EdEdge* edges)
{
    int counts[MAX_SECTORS] = {0};
    int total_votes = 0;

    // 1) Majority vote from linedefs
    for (int i = 0; i < L->num_edges; ++i) {
        int e_index = L->edges[i];
        int ld_index = edges[e_index].linedef_index;
        if (ld_index < 0 || ld_index >= num_linedefs) continue;

        Linedef* ld = &linedefs[ld_index];

        int fs = EditorOps_GetFrontSectorIndex(ld);
        int bs = EditorOps_GetBackSectorIndex(ld);

        if (fs >= 0 && fs < MAX_SECTORS) { counts[fs]++; total_votes++; }
        if (bs >= 0 && bs < MAX_SECTORS) { counts[bs]++; total_votes++; }
    }

    // No votes at all → only fresh linedefs → definitely a new room
    if (total_votes == 0)
        return -1;

    // 2) Find best sector by vote count
    int best_sector = -1;
    int best_count  = 0;

    for (int i = 0; i < num_sectors; ++i) {
        if (counts[i] > best_count) {
            best_count  = counts[i];
            best_sector = i;
        }
    }

    if (best_sector < 0)
        return -1;

    // 3) Heuristic: only reuse if this loop is "mostly" that sector already.
    //    This avoids attaching brand‑new rooms (with just one shared wall)
    //    to an existing corridor/room.
    float ratio = 0.0f;
    if (L->num_edges > 0)
        ratio = (float)best_count / (float)L->num_edges;

    // Require at least 50% of the loop’s edges to already reference that sector.
    if (ratio < 0.5f)
        return -1;

    return best_sector;
}

// Decide if centroid is on left or right of a linedef
static float point_side(Vec2 a, Vec2 b, Vec2 p)
{
    // cross((b - a), (p - a))
    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);
}

static void build_portal_loop_map(
    const EdSector* secs,
    int scount,
    const EdEdge* edges,
    int* ld_front_loop,
    int* ld_back_loop)
{
    // init to "no loop"
    for (int i = 0; i < MAX_LINEDEFS; ++i) {
        ld_front_loop[i] = -1;
        ld_back_loop[i]  = -1;
    }

    // First: same-linedef-index case (cheap, SAFE)
    int first_loop_for_ld[MAX_LINEDEFS];
    for (int i = 0; i < MAX_LINEDEFS; ++i)
        first_loop_for_ld[i] = -1;

    for (int li = 0; li < scount; ++li) {
        const EdLoop* L = &secs[li].loop;

        for (int e = 0; e < L->num_edges; ++e) {
            int edge_index = L->edges[e];
            int ld_index   = edges[edge_index].linedef_index;
            if (ld_index < 0 || ld_index >= num_linedefs) continue;

            int prev = first_loop_for_ld[ld_index];
            if (prev < 0) {
                first_loop_for_ld[ld_index] = li;
            } else if (prev != li) {
                const EdLoop* LA = &secs[prev].loop;
                const EdLoop* LB = &secs[li].loop;

                Vec2 cA = loop_centroid(LA);
                Vec2 cB = loop_centroid(LB);

                Linedef* ld = &linedefs[ld_index];
                Vec2 a = ld->v1;
                Vec2 b = ld->v2;

                float sideA = point_side(a, b, cA);
                float sideB = point_side(a, b, cB);

                if (sideA > 0.0f && sideB < 0.0f) {
                    ld_front_loop[ld_index] = prev;
                    ld_back_loop[ld_index]  = li;
                } else if (sideA < 0.0f && sideB > 0.0f) {
                    ld_front_loop[ld_index] = li;
                    ld_back_loop[ld_index]  = prev;
                }
            }
        }
    }
}

// TODO "Old Room D" seems to "break" after using this function?
void EditorSectors_AssignToRuntime(void)
{
    const EdSector* secs  = EditorSectors_GetAll();
    int scount            = EditorSectors_GetCount();
    const EdEdge* edges   = EditorTopo_GetEdges();

    if (!secs || scount <= 0 || !edges) {
        printf("EditorSectors_AssignToRuntime: nothing to assign\n");
        return;
    }

    // Snapshot which linedefs originally had a back side
    bool had_back[MAX_LINEDEFS];
    for (int i = 0; i < num_linedefs; ++i) {
        had_back[i] = (linedefs[i].back != NULL);
    }

    // Build map: for each linedef, which loop is front/back (if any)
    int ld_front_loop[MAX_LINEDEFS];
    int ld_back_loop [MAX_LINEDEFS];
    build_portal_loop_map(secs, scount, edges, ld_front_loop, ld_back_loop);

    printf("Assigning %d editor sectors to runtime (smart)...\n", scount);

    for (int i = 0; i < scount; ++i) {

        const EdLoop* L = &secs[i].loop;

        // 1) Try to reuse an existing sector
        int sector_id = guess_existing_sector_for_loop(L, edges);
        int src_sector_for_props = sector_id;

        if (sector_id < 0) {
            sector_id = EditorOps_CreateSector();
            printf("  Created new sector %d for loop %d\n", sector_id, i);

            // Try to find a neighbor sector to copy properties from
            for (int e = 0; e < L->num_edges; ++e) {
                int edge_index = L->edges[e];
                int ld_index   = edges[edge_index].linedef_index;
                if (ld_index < 0 || ld_index >= num_linedefs) continue;

                Linedef* ld = &linedefs[ld_index];
                int fs = EditorOps_GetFrontSectorIndex(ld);
                int bs = EditorOps_GetBackSectorIndex(ld);

                if (fs >= 0) { src_sector_for_props = fs; break; }
                if (bs >= 0) { src_sector_for_props = bs; break; }
            }

            if (src_sector_for_props >= 0) {
                EditorOps_CopySectorProps(sector_id, src_sector_for_props);
                printf("    Copied properties from sector %d\n", src_sector_for_props);
            }
        } else {
            printf("  Reusing existing sector %d for loop %d\n", sector_id, i);
        }

        // 2) Assign linedefs around the loop to this sector (SAFE MODE + portals)
        Vec2 c = loop_centroid(L);

        for (int e = 0; e < L->num_edges; ++e) {
            int edge_index = L->edges[e];
            int ld_index   = edges[edge_index].linedef_index;
            if (ld_index < 0 || ld_index >= num_linedefs) continue;

            Linedef* ld = &linedefs[ld_index];

            int fs_old = EditorOps_GetFrontSectorIndex(ld);
            int bs_old = EditorOps_GetBackSectorIndex(ld);

            // Is this linedef a shared edge between two loops?
            int portal_front_loop = ld_front_loop[ld_index];
            int portal_back_loop  = ld_back_loop [ld_index];
            bool is_portal_edge   = (portal_front_loop >= 0 && portal_back_loop >= 0);

            if (is_portal_edge) {
                // This linedef is used by two loops → make it two-sided.

                // If THIS loop is the "front" loop for this linedef:
                if (portal_front_loop == i) {
                    if (fs_old < 0)
                        EditorOps_AssignLinedefFrontSector(ld_index, sector_id);
                }
                // If THIS loop is the "back" loop for this linedef:
                if (portal_back_loop == i) {
                    if (bs_old < 0)
                        EditorOps_AssignLinedefBackSector(ld_index, sector_id);
                }

                // ⭐ REQUIRED FIX: make portal wall invisible
                if (ld->front) ld->front->tex_id_mid = -1;
                if (ld->back)  ld->back->tex_id_mid  = -1;

                // Don't apply the generic logic below for portal edges
                continue;
            }

            // Non-portal edge: ensure this loop gets a FRONT sector on its boundary

            // If this linedef already has BOTH sides → don't touch it
            if (fs_old >= 0 && bs_old >= 0)
                continue;

            // If it has a front sector different from our chosen one → leave it alone
            if (fs_old >= 0 && fs_old != sector_id)
                continue;

            // If neither side is set yet, give this loop the FRONT side.
            if (fs_old < 0 && bs_old < 0) {
                EditorOps_AssignLinedefFrontSector(ld_index, sector_id);
                continue;
            }

            // If front is already our sector and there used to be a back,
            // we can safely restore/keep a back side too.
            if (fs_old == sector_id && bs_old < 0 && had_back[ld_index]) {
                // Use centroid side only to decide if we want to put the back on this loop
                Vec2 a = ld->v1;
                Vec2 b = ld->v2;
                float side = point_side(a, b, c);

                if (side <= 0.0f) {
                    EditorOps_AssignLinedefBackSector(ld_index, sector_id);
                }
            }
        }
    }

    g_editor_dirty = true;
}
