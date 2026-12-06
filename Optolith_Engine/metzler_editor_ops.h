
// metzler_editor_ops.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "metzler_types.h"
#include <stdbool.h>

int  EditorOps_AddVertex(Vec2 pos);          // if you later store vertices
int  EditorOps_AddLinedef(Vec2 v1, Vec2 v2, int front_sd, int back_sd);
void EditorOps_MoveVertex(int index, Vec2 new_pos); // if you add vertex array
void EditorOps_SetSectorHeights(int sector, float floor_z, float ceil_z);
void EditorOps_SetSectorLight(int sector, int light);
void EditorOps_SetSidedefTexture(int sidedef, int tex_id_mid);
void EditorOps_AddActor(Vec3 pos, int kind);
int EditorOps_CreateSector(void);
void EditorOps_AssignLinedefFrontSector(int linedef_index, int sector_index);
void EditorOps_CopySectorProps(int dst, int src);
void EditorOps_AssignLinedefBackSector(int linedef_index, int sector_index);

int EditorOps_GetFrontSectorIndex(const Linedef* ld);
int EditorOps_GetBackSectorIndex(const Linedef* ld);
int EditorOps_GetSectorIndex(const Sector* s);

void EditorOps_DeleteLinedef(int index);
void EditorOps_DeleteVertex(int vindex);
void EditorOps_DeleteActor(int index);
