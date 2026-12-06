
// metzler_editor_topology.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_topology.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static EdEdge g_ed_edges[MAX_LINEDEFS];
static int    g_ed_num_edges = 0;

static EdAdj  g_ed_adj[MAX_VERTICES];

static int find_vertex_index(Vec2 p)
{
    const Vec2* verts = World_GetVertices();
    int count = World_GetNumVertices();

    for (int i = 0; i < count; i++) {
        if (fabsf(verts[i].x - p.x) < 0.0001f &&
            fabsf(verts[i].y - p.y) < 0.0001f)
        {
            return i;
        }
    }
    return -1;
}

const EdEdge* EditorTopo_GetEdges(void)
{
    return g_ed_edges;
}

const EdAdj* EditorTopo_GetAdjacency(void)
{
    return g_ed_adj;
}

static int edge_other_vertex(int e, int v)
{
    return (g_ed_edges[e].v1 == v) ? g_ed_edges[e].v2 : g_ed_edges[e].v1;
}

int EditorTopo_FindLoops(int* out_loops, int max_loops)
{
    int loop_count = 0;
    int vcount = World_GetNumVertices();

    for (int start_v = 0; start_v < vcount; start_v++) {

        const EdAdj* adj = &g_ed_adj[start_v];
        if (adj->count < 2)
            continue;

        for (int i = 0; i < adj->count; i++) {
            int e0 = adj->edges[i];
            int curr_v = edge_other_vertex(e0, start_v);
            int prev_e = e0;

            for (int steps = 0; steps < 128; steps++) {

                const EdAdj* adj2 = &g_ed_adj[curr_v];

                int next_e = -1;

                for (int j = 0; j < adj2->count; j++) {
                    int e = adj2->edges[j];
                    if (e != prev_e) {
                        next_e = e;
                        break;
                    }
                }

                if (next_e < 0)
                    break;

                int next_v = edge_other_vertex(next_e, curr_v);

                if (next_v == start_v) {
                    if (loop_count < max_loops) {
                        out_loops[loop_count++] = e0;
                    }
                    break;
                }

                prev_e = next_e;
                curr_v = next_v;
            }
        }
    }

    return loop_count;
}

void EditorTopo_Rebuild(void)
{
    printf("EditorTopo_Rebuild...\n");

    g_ed_num_edges = 0;
    memset(g_ed_adj, 0, sizeof(g_ed_adj));

    const Linedef* lds = World_GetLinedefs();
    int ld_count = World_GetNumLinedefs();

    const Vec2* verts = World_GetVertices();
    int vcount = World_GetNumVertices();

    if (!verts || vcount <= 0) {
        printf("EditorTopo: no vertices\n");
        return;
    }

    for (int i = 0; i < ld_count; i++) {
        const Linedef* ld = &lds[i];

        // 🔴 IMPORTANT: skip zero-length (dummy) linedefs used only to create vertices
        float dx = ld->v2.x - ld->v1.x;
        float dy = ld->v2.y - ld->v1.y;
        if (fabsf(dx) < 1e-5f && fabsf(dy) < 1e-5f) {
            continue;
        }

        int v1 = find_vertex_index(ld->v1);
        int v2 = find_vertex_index(ld->v2);

        if (v1 < 0 || v2 < 0) {
            printf("EditorTopo: WARNING: linedef %d has unmapped vertices\n", i);
            continue;
        }

        if (g_ed_num_edges >= MAX_LINEDEFS) {
            printf("EditorTopo: edge overflow\n");
            break;
        }

        int e = g_ed_num_edges++;
        g_ed_edges[e].v1 = v1;
        g_ed_edges[e].v2 = v2;
        g_ed_edges[e].linedef_index = i;

        if (g_ed_adj[v1].count < 32)
            g_ed_adj[v1].edges[g_ed_adj[v1].count++] = e;
        if (g_ed_adj[v2].count < 32)
            g_ed_adj[v2].edges[g_ed_adj[v2].count++] = e;
    }

    printf("EditorTopo: built %d edges\n", g_ed_num_edges);
}

// Very simple DFS-based loop finder.
// It’s conservative: finds small, simple loops first.
int EditorTopo_BuildLoops(EdLoop* out_loops, int max_loops)
{
    int vcount = World_GetNumVertices();
    int loop_count = 0;

    bool edge_used[MAX_LINEDEFS] = {0};

    for (int start_v = 0; start_v < vcount; ++start_v) {
        const EdAdj* adj = &g_ed_adj[start_v];
        if (adj->count < 2)
            continue;

        for (int i = 0; i < adj->count; ++i) {
            int e0 = adj->edges[i];
            if (edge_used[e0])
                continue;

            EdLoop loop = (EdLoop){0};
            int curr_v = start_v;
            int curr_e = e0;

            loop.vertices[loop.num_vertices++] = curr_v;
            loop.edges[loop.num_edges++] = curr_e;

            int next_v = edge_other_vertex(curr_e, curr_v);
            curr_v = next_v;

            for (int steps = 0; steps < 128; ++steps) {
                if (curr_v == start_v) {
                    if (loop.num_vertices < 3)
                        break;

                    if (loop_count < max_loops) {
                        out_loops[loop_count++] = loop;
                        for (int k = 0; k < loop.num_edges; ++k)
                            edge_used[loop.edges[k]] = true;
                    }
                    break;
                }

                const EdAdj* adj2 = &g_ed_adj[curr_v];
                int next_e = -1;

                for (int j = 0; j < adj2->count; ++j) {
                    int e = adj2->edges[j];
                    if (e == curr_e)
                        continue;
                    next_e = e;
                    break;
                }

                if (next_e < 0)
                    break;

                if (loop.num_edges >= 63 || loop.num_vertices >= 63)
                    break;

                loop.edges[loop.num_edges++] = next_e;
                loop.vertices[loop.num_vertices++] = curr_v;

                curr_e = next_e;
                curr_v = edge_other_vertex(curr_e, curr_v);
            }
        }
    }

    printf("EditorTopo: found %d loops\n", loop_count);
    return loop_count;
}

void Editor_DebugDumpLoops(void)
{
    EdLoop loops[128];
    int n = EditorTopo_BuildLoops(loops, 128);

    const Vec2* verts = World_GetVertices();

    printf("=== TOPOLOGY LOOPS (%d) ===\n", n);

    for (int i = 0; i < n; ++i) {
        EdLoop* L = &loops[i];
        printf("Loop %d: %d vertices\n", i, L->num_vertices);

        for (int j = 0; j < L->num_vertices; ++j) {
            int vi = L->vertices[j];
            Vec2 p = verts[vi];
            printf("  v%d = (%f, %f)\n", vi, (double)p.x, (double)p.y);
        }
    }
}

