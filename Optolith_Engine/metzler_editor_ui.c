
// metzler_editor_ui.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_ui.h"

// For now, this is just a placeholder.
// Later you can plug in Dear ImGui or your own UI.

void EditorUI_Init(void)
{
}

void EditorUI_Shutdown(void)
{
}


void EditorUI_Render(void)
{
 /*   // Pseudo-code
    switch (g_editor_selection.type) {
        case EDITOR_SEL_SECTOR: {
            EdSector* s = &g_ed_sectors[g_editor_selection.index];
            // draw panel: floor_z, ceil_z, light, textures
            // on change: call EditorOps_SetSectorHeights, EditorOps_SetSectorLight, etc.
        } break;
        case EDITOR_SEL_LINEDEF: {
            EdLinedef* ld = &g_ed_linedefs[g_editor_selection.index];
            // flags, textures, specials
        } break;
        case EDITOR_SEL_ACTOR: {
            // actor type, angle, flags
        } break;
        default: break;
    }*/
}


/*
TODO
Texture browser
Maintain a list of texture IDs and names.

Render a scrollable grid of thumbnails (using draw_textured_rect_gl).

When user clicks a texture, store g_editor_current_texture.

When a wall/sector is selected and user clicks “Apply”, call EditorOps_SetSidedefTexture or sector texture setters.
*/




