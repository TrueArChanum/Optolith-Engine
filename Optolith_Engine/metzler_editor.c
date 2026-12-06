
// metzler_editor.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor.h"
#include "metzler_bsp.h"
#include "metzler_editor_rebuild.h"
#include "metzler_editor_2d.h"
#include "metzler_editor_sector_assign.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor_ui.h"
#include "metzler_editor_tools.h"
#include "metzler_geometry.h"
#include "metzler_map_loader.h"
#include "metzler_render_world.h"
#include "metzler_world.h"

EditorViewMode  g_editor_view      = EDITOR_VIEW_2D;
EditorSelection g_editor_selection = { EDITOR_SEL_NONE, -1 };
bool            g_editor_dirty     = false;

void Editor_Init(void)
{
    g_editor_view = EDITOR_VIEW_3D;

    g_editor_selection.type  = EDITOR_SEL_NONE;
    g_editor_selection.index = -1;

    Editor2D_Init();
    EditorTools_Init();
    EditorUI_Init();
}

void Editor_Shutdown(void)
{
    Editor2D_Shutdown();
    EditorTools_Shutdown();
    EditorUI_Shutdown();

}

void Editor_HandleEvent(const SDL_Event* e)
{
    if (e->type == SDL_KEYDOWN) {
        SDL_Keycode key = e->key.keysym.sym;

        if (key == SDLK_F1) {
            g_editor_view = EDITOR_VIEW_2D;
            printf("Switching to 2D mode!\n");
            g_cfg.use_depth = false;
        }
        else if (key == SDLK_F2) {
            g_editor_view = EDITOR_VIEW_3D;
            printf("Switching to 3D mode!\n");
            g_cfg.use_depth = true;
        }
    }

    if (g_editor_view == EDITOR_VIEW_2D) {

        if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_0) {

            printf("Rebuilding runtime sectors from loops...\n");

            // 0) Free old BSP data
            BSP_Free();

            // 1) Rebuild editor topology
            World_RebuildVertexList();

            // ⭐ Split Linedefs
            World_SplitLinedefsAtVertices();
            World_RebuildVertexList();

            EditorTopo_Rebuild();
            EditorSectors_Rebuild();

            // 2) Assign runtime sectors
            EditorSectors_AssignToRuntime();

            // 3) Rebuild BSP
            BSP_Build();
            BSP_AssignSubsectorSectors();

            // 4) Rebuild geometry
            for (int i = 0; i < num_subsectors; i++)
                Geometry_BuildForSubsector(&subsectors[i]);

            // 5) Upload geometry
            for (int i = 0; i < num_subsectors; i++)
                RenderWorld_UploadSubsector(&subsectors[i]);

            // DE-BUG
            Editor_DebugDumpLoops();
        }

        Editor2D_HandleEvent(e);
    }
}

void Editor_Update(float dt)
{
    if (g_editor_dirty) {
        EditorRebuild_World();
        g_editor_dirty = false;
    }

    if (g_editor_view == EDITOR_VIEW_2D)
        Editor2D_Update(dt);
    // 3D mode uses editor_update() movement + Game_Render()

    EditorTools_Update(dt);
}

void Editor_Render(void)
{

    if (g_editor_view == EDITOR_VIEW_2D)
        Editor2D_Render();
    // 3D mode draws nothing here — Game_Render() already drew the world

    EditorUI_Render();
}
