
// metzler_editor_topology.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "metzler_world.h"
#include <stdbool.h>

typedef struct {
    int v1;
    int v2;
    int linedef_index;
} EdEdge;

typedef struct {
    int edges[32];
    int count;
} EdAdj;

// 🔹 New: editor-side loop (candidate sector boundary)
typedef struct {
    int vertices[64];   // indices into World_GetVertices()
    int num_vertices;

    int edges[64];      // indices into g_ed_edges[]
    int num_edges;
} EdLoop;

void        EditorTopo_Rebuild(void);
int         EditorTopo_GetNumEdges(void);
const EdEdge* EditorTopo_GetEdges(void);
const EdAdj*  EditorTopo_GetAdjacency(void);

int EditorTopo_FindLoops(int* out_loops, int max_loops);

int EditorTopo_BuildLoops(EdLoop* out_loops, int max_loops);

void Editor_DebugDumpLoops(void);
