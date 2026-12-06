
// metzler_editor_tools.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_tools.h"
#include "metzler_editor.h"
#include "metzler_editor_2d.h"
#include "metzler_editor_ops.h"   // 🔹 for EditorOps_MoveVertex
#include "metzler_world.h"

EditorTool g_editor_tool = TOOL_SELECT;

// CREATE LINE TOOL STATE
bool s_creating_line = false;
int  s_line_start_vertex = -1;

// 🔹 Simple drag state for MOVE tool
static bool s_dragging_vertex = false;
static int  s_drag_vertex_index = -1;

void EditorTools_Init(void)
{
    g_editor_tool = TOOL_SELECT;
    s_dragging_vertex = false;
    s_drag_vertex_index = -1;
}

void EditorTools_Shutdown(void)
{
}

static float g_snap_size = 1.0f; // or 0.5f, 8.0f, whatever feels right TODO tune.

static Vec2 SnapToGrid(Vec2 p)
{
    Vec2 r;
    r.x = roundf(p.x / g_snap_size) * g_snap_size;
    r.y = roundf(p.y / g_snap_size) * g_snap_size;
    return r;
}

static void EditorTool_Select_HandleEvent(const SDL_Event* e)
{

    // 0) Delete stuff
    if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_DELETE) {
        if (g_editor_selection.type == EDITOR_SEL_LINEDEF) {
            EditorOps_DeleteLinedef(g_editor_selection.index);
            g_editor_selection.type = EDITOR_SEL_NONE;
            g_editor_selection.index = -1;
            return;
        }

        if (g_editor_selection.type == EDITOR_SEL_VERTEX) {
            EditorOps_DeleteVertex(g_editor_selection.index);
            g_editor_selection.type = EDITOR_SEL_NONE;
            g_editor_selection.index = -1;
            return;
        }

        if (g_editor_selection.type == EDITOR_SEL_ACTOR) {
            EditorOps_DeleteActor(g_editor_selection.index);
            g_editor_selection.type = EDITOR_SEL_NONE;
            g_editor_selection.index = -1;
            return;
        }
    }

    if (e->type != SDL_MOUSEBUTTONDOWN ||
        e->button.button != SDL_BUTTON_LEFT)
        return;

    // Raw window coords
    int win_x = e->button.x;
    int win_y = e->button.y;

    // Convert to offscreen coords
    int mx = win_x / g_cfg.scale;
    int my = win_y / g_cfg.scale;

    printf("\n=== SELECT TOOL CLICK ===\n");
    printf("Window coords:   (%d, %d)\n", win_x, win_y);
    printf("Offscreen coords:(%d, %d)  scale=%d\n", mx, my, g_cfg.scale);

    // Convert to world coords
    Vec2 p = Editor2D_ScreenToWorld(mx, my);
    printf("World coords:    (%f, %f)\n", (double)p.x, (double)p.y);

    int idx;

    // 1) Vertex picking
    printf("Checking vertices...\n");
    if (Editor2D_PickVertex(p, &idx)) {
        g_editor_selection.type = EDITOR_SEL_VERTEX;
        g_editor_selection.index = idx;
        return;
    } else {
        printf("No vertex hit.\n");
    }

    // 2) Linedef picking
    printf("Checking linedefs...\n");
    if (Editor2D_PickLinedef(p, &idx)) {
        g_editor_selection.type = EDITOR_SEL_LINEDEF;
        g_editor_selection.index = idx;
        return;
    } else {
        printf("No linedef hit.\n");
    }

    // 3) Actor picking
    printf("Checking actors...\n");
    if (Editor2D_PickActor(p, &idx)) {
        g_editor_selection.type = EDITOR_SEL_ACTOR;
        g_editor_selection.index = idx;
        return;
    } else {
        printf("No actor hit.\n");
    }

    // 4) Nothing
    printf(">>> NOTHING SELECTED\n");
    g_editor_selection.type = EDITOR_SEL_NONE;
    g_editor_selection.index = -1;
}

// 🔹 MOVE tool mouse handling
static void EditorTool_Move_HandleEvent(const SDL_Event* e)
{
    // Start drag on LMB down: pick a vertex under cursor
    if (e->type == SDL_MOUSEBUTTONDOWN &&
        e->button.button == SDL_BUTTON_LEFT)
    {
        int win_x = e->button.x;
        int win_y = e->button.y;

        int mx = win_x / g_cfg.scale;
        int my = win_y / g_cfg.scale;

        Vec2 p = Editor2D_ScreenToWorld(mx, my);

        int idx;
        if (Editor2D_PickVertex(p, &idx)) {
            printf("MOVE: start dragging vertex %d\n", idx);
            g_editor_selection.type  = EDITOR_SEL_VERTEX;
            g_editor_selection.index = idx;

            s_dragging_vertex   = true;
            s_drag_vertex_index = idx;
        }
    }

    // End drag on LMB up
    if (e->type == SDL_MOUSEBUTTONUP &&
        e->button.button == SDL_BUTTON_LEFT)
    {
        if (s_dragging_vertex) {
            printf("MOVE: stop dragging vertex %d\n", s_drag_vertex_index);
        }
        s_dragging_vertex   = false;
        s_drag_vertex_index = -1;
    }

    // While dragging: update vertex position to follow mouse
    if (e->type == SDL_MOUSEMOTION && s_dragging_vertex && s_drag_vertex_index >= 0)
    {
        int win_x = e->motion.x;
        int win_y = e->motion.y;

        int mx = win_x / g_cfg.scale;
        int my = win_y / g_cfg.scale;

        Vec2 p = Editor2D_ScreenToWorld(mx, my);

        // 🔹 snap dragged vertex to grid
        p = SnapToGrid(p);

        EditorOps_MoveVertex(s_drag_vertex_index, p);
    }
}

static int pick_or_create_vertex(Vec2 world_pos)
{
    // 🔹 snap the click to grid first
    world_pos = SnapToGrid(world_pos);

    int idx;

    // Try picking an existing vertex (now using snapped position)
    if (Editor2D_PickVertex(world_pos, &idx)) {
        return idx;
    }

    // Otherwise create a new vertex
    int vcount = World_GetNumVertices();
    if (vcount >= MAX_VERTICES) {
        printf("Cannot create vertex: MAX_VERTICES reached\n");
        return -1;
    }

    int new_idx = EditorOps_AddVertex(world_pos);
    printf("Created new vertex %d at (%f, %f)\n", new_idx, (double)world_pos.x, (double)world_pos.y);
    return new_idx;
}

static void EditorTool_CreateLine_HandleEvent(const SDL_Event* e)
{
    if (e->type != SDL_MOUSEBUTTONDOWN ||
        e->button.button != SDL_BUTTON_LEFT)
        return;

    int mx = e->button.x / g_cfg.scale;
    int my = e->button.y / g_cfg.scale;

    Vec2 world = Editor2D_ScreenToWorld(mx, my);

    if (!s_creating_line) {
        // First click → pick or create start vertex
        s_line_start_vertex = pick_or_create_vertex(world);
        if (s_line_start_vertex >= 0) {
            s_creating_line = true;
            printf("CreateLine: start vertex = %d\n", s_line_start_vertex);
        }
        return;
    }

    // Second click → pick or create end vertex
    int end_vertex = pick_or_create_vertex(world);
    if (end_vertex < 0) {
        printf("CreateLine: invalid end vertex\n");
        s_creating_line = false;
        return;
    }

    if (end_vertex == s_line_start_vertex) {
        printf("CreateLine: same vertex, ignoring\n");
        s_creating_line = false;
        return;
    }

    // Get actual positions
    const Vec2* verts = World_GetVertices();
    Vec2 v1 = verts[s_line_start_vertex];
    Vec2 v2 = verts[end_vertex];

    // Create linedef
    int ld = EditorOps_AddLinedef(v1, v2, -1, -1);
    if (ld >= 0) {
        printf("CreateLine: linedef %d created\n", ld);
    } else {
        printf("CreateLine: FAILED to create linedef\n");
    }

    // Rebuild vertex list + BSP
    World_RebuildVertexList();
    g_editor_dirty = true;

    // Reset tool state
    s_creating_line = false;
    s_line_start_vertex = -1;
}

void EditorTools_HandleEvent(const SDL_Event* e)
{
    if (e->type == SDL_KEYDOWN) {
        switch (e->key.keysym.sym) {
            case SDLK_1: g_editor_tool = TOOL_SELECT; break;
            case SDLK_2: g_editor_tool = TOOL_MOVE; break;
            case SDLK_3: g_editor_tool = TOOL_CREATE_LINE; break;
            case SDLK_4: g_editor_tool = TOOL_HEIGHT; break;
            case SDLK_5: g_editor_tool = TOOL_TEXTURE; break;
            case SDLK_6: g_editor_tool = TOOL_ACTOR; break;
        }
    }

    switch (g_editor_tool) {
        case TOOL_SELECT:
            EditorTool_Select_HandleEvent(e);
            break;

        case TOOL_MOVE:
            EditorTool_Move_HandleEvent(e);
            break;

        case TOOL_CREATE_LINE:
            EditorTool_CreateLine_HandleEvent(e);
            break;

        default:
            break;
    }
}

void EditorTools_Update(float dt)
{
    (void)dt;
    // MOVE tool is event‑driven for now (no per‑frame logic needed)
}
