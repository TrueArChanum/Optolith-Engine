
// metzler_editor_sectors.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "metzler_editor_topology.h"

typedef struct {
    EdLoop loop;      // boundary polygon
    int sector_id;    // index into runtime sectors[] (optional for now)
} EdSector;

void EditorSectors_Rebuild(void);
int  EditorSectors_GetCount(void);
const EdSector* EditorSectors_GetAll(void);
