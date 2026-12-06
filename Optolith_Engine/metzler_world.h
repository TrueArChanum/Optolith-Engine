
// metzler_world.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"

#define MAX_SECTORS     256
#define MAX_SIDEDEFS    512
#define MAX_LINEDEFS    1024
#define MAX_SEGS        4096
#define MAX_SUBSECTORS  2048
#define MAX_VERTICES    4096   // 🔹 new: editable vertex pool limit

// Global world data
extern Sector    sectors[MAX_SECTORS];
extern int       num_sectors;

extern Sidedef   sidedefs[MAX_SIDEDEFS];
extern int       num_sidedefs;

extern Linedef   linedefs[MAX_LINEDEFS];
extern int       num_linedefs;

extern Seg       segs[MAX_SEGS];
extern int       num_segs;

extern Subsector subsectors[MAX_SUBSECTORS];
extern int       num_subsectors;

extern BSPNode*  bsp_root;

// Lifecycle
void World_Init(void);
void World_Shutdown(void);

// Accessors
int           World_GetNumVertices(void);
const Vec2*   World_GetVertices(void);
// (optional, for editor logic)
int           World_GetVertexRefcount(int index);

int           World_GetNumLinedefs(void);
const Linedef* World_GetLinedefs(void);

int           World_GetNumSectors(void);
const Sector* World_GetSectors(void);

// Seg builder entry point (used by BSP)
int World_GetSegs(Seg* out_segs, int max_segs);

// Rebuild vertex pool from linedefs (used on load / big edits)
void World_RebuildVertexList(void);

void World_SplitLinedefsAtVertices(void);

