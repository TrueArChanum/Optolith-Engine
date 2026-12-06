
// metzler_editor_2d.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "metzler_editor_2d.h"
#include "OpenGL_context.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"
#include "metzler_actors.h"
#include "metzler_editor_sectors.h"
#include "metzler_editor_tools.h"
#include "metzler_player.h"
#include "metzler_world.h"
#include "metzler_editor.h"
#include "OpenGL_offscreen.h"

#include <GL/glew.h>
#include <math.h>

// Simple 2D camera in world space
static float cam_x   = 0.0f;
static float cam_y   = 0.0f;
static float cam_zoom = 10.0f; // world units visible vertically

static void world_to_screen(Vec2 w, int* out_x, int* out_y)
{
    float aspect = (float)g_off.width / (float)g_off.height;
    float half_h = cam_zoom * 0.5f;
    float half_w = half_h * aspect;

    float nx = (w.x - cam_x) / half_w;  // -1..1
    float ny = (w.y - cam_y) / half_h;  // -1..1

    float sx = (nx * 0.5f + 0.5f) * (float)g_off.width;
    float sy = (1.0f - (ny * 0.5f + 0.5f)) * (float)g_off.height;

    *out_x = (int)sx;
    *out_y = (int)sy;
}

void Editor2D_Init(void)
{
    cam_x    = 0.0f;
    cam_y    = 0.0f;
    cam_zoom = 10.0f;
}

void Editor2D_Shutdown(void)
{
}

Vec2 Editor2D_ScreenToWorld(int mx, int my)
{
    float aspect = (float)g_off.width / (float)g_off.height;
    float half_h = cam_zoom * 0.5f;
    float half_w = half_h * aspect;

    // NDC [-1,1]
    float nx = (float)mx / (float)g_off.width  * 2.0f - 1.0f;
    float ny = 1.0f - (float)my / (float)g_off.height * 2.0f;

    Vec2 p;
    p.x = cam_x + nx * half_w;
    p.y = cam_y + ny * half_h;
    return p;
}

float point_segment_distance(Vec2 p, Vec2 a, Vec2 b)
{
    float vx = b.x - a.x;
    float vy = b.y - a.y;

    float wx = p.x - a.x;
    float wy = p.y - a.y;

    float c1 = vx * wx + vy * wy;
    if (c1 <= 0.0f) {
        float dx = p.x - a.x;
        float dy = p.y - a.y;
        return sqrtf(dx*dx + dy*dy);
    }

    float c2 = vx * vx + vy * vy;
    if (c2 <= c1) {
        float dx = p.x - b.x;
        float dy = p.y - b.y;
        return sqrtf(dx*dx + dy*dy);
    }

    float t = c1 / c2;
    float projx = a.x + t * vx;
    float projy = a.y + t * vy;

    float dx = p.x - projx;
    float dy = p.y - projy;
    return sqrtf(dx*dx + dy*dy);
}

bool Editor2D_PickLinedef(Vec2 p, int* out_index)
{
    const float PICK_DIST = 0.15f;

    int count = World_GetNumLinedefs();
    const Linedef* lds = World_GetLinedefs();

    for (int i = 0; i < count; i++) {
        float d = point_segment_distance(p, lds[i].v1, lds[i].v2);

        if (d < PICK_DIST) {
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

bool Editor2D_PickVertex(Vec2 p, int* out_index)
{
    const float PICK_DIST = 0.35f;

    int count = World_GetNumVertices();
    const Vec2* verts = World_GetVertices();

    printf("Vertex count = %d\n", count);

    if (!verts) {
        printf("ERROR: World_GetVertices() returned NULL!\n");
        return false;
    }

    for (int i = 0; i < count; i++) {

        float dx = p.x - verts[i].x;
        float dy = p.y - verts[i].y;
        float d = sqrtf(dx*dx + dy*dy);

        if (d < PICK_DIST) {
            if (out_index) *out_index = i;
            return true;
        }
    }

    return false;
}

bool Editor2D_PickActor(Vec2 p, int* out_index)
{
    const float PICK_DIST = 0.3f;

    for (int i = 0; i < num_actors; i++) {
        float dx = p.x - actors[i].pos.x;
        float dy = p.y - actors[i].pos.z;
        float d = sqrtf(dx*dx + dy*dy);

        printf("  Actor %d at (%f,%f) dist=%f\n", i, (double)actors[i].pos.x, (double)actors[i].pos.z, (double)d);

        if (d < PICK_DIST) {
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

void Editor2D_HandleEvent(const SDL_Event* e)
{
    // Zoom with mouse wheel
    if (e->type == SDL_MOUSEWHEEL) {
        if (e->wheel.y > 0) cam_zoom *= 0.9f;
        if (e->wheel.y < 0) cam_zoom *= 1.1f;
        if (cam_zoom < 1.0f) cam_zoom = 1.0f;
    }

    // Simple panning with middle mouse drag
    static bool panning = false;
    static int last_x = 0, last_y = 0;

    if (e->type == SDL_MOUSEBUTTONDOWN && e->button.button == SDL_BUTTON_MIDDLE) {
        panning = true;
        last_x = e->button.x;
        last_y = e->button.y;
    }

    if (e->type == SDL_MOUSEBUTTONUP &&
        e->button.button == SDL_BUTTON_MIDDLE) {
        panning = false;
        }
        if (e->type == SDL_MOUSEMOTION && panning) {
            int dx = e->motion.x - last_x;
            int dy = e->motion.y - last_y;
            last_x = e->motion.x;
            last_y = e->motion.y;

            float aspect = (float)g_off.width / (float)g_off.height;
            float half_h = cam_zoom * 0.5f;
            float half_w = half_h * aspect;

            // screen pixels → world units
            float sx = (float)dx / (float)g_off.width;
            float sy = (float)dy / (float)g_off.height;

            cam_x -= sx * 2.0f * half_w;
            cam_y += sy * 2.0f * half_h;
        }

        // forward event to tool system
        EditorTools_HandleEvent(e);
}

void Editor2D_Update(float dt)
{
    float move_speed = 1.0f * dt * cam_zoom;

    const Uint8* keys = SDL_GetKeyboardState(NULL);

    // Move UP (W)
    if (keys[SDL_SCANCODE_W]) {
        cam_y += move_speed;
    }
    // Move DOWN (S)
    if (keys[SDL_SCANCODE_S]) {
        cam_y -= move_speed;
    }
    // Move LEFT (A)
    if (keys[SDL_SCANCODE_A]) {
        cam_x -= move_speed;
    }
    // Move RIGHT (D)
    if (keys[SDL_SCANCODE_D]) {
        cam_x += move_speed;
    }
}

static void draw_line_world(Vec2 a, Vec2 b, SDL_Color color)
{
    int x1, y1, x2, y2;
    world_to_screen(a, &x1, &y1);
    world_to_screen(b, &x2, &y2);

    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);

    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;

    int err = dx - dy;

    int x = x1;
    int y = y1;

    // ⭐ 1) Zoom‑adaptive step
    int zoom_step = (int)(1.0f / cam_zoom * 40.0f);

    if (zoom_step < 1) zoom_step = 1;
    if (zoom_step > 50) zoom_step = 50;

    // ⭐ 2) Skip every Nth dot
    int skip_step = 2;   // draw every 2nd dot

    // ⭐ Combined step
    int step = zoom_step * skip_step;

    // ⭐ 3) Hard cap
    const int MAX_STEPS = 100;
    int counter = 0;
    int drawn = 0;

    while (true) {

        if ((counter % step) == 0) {
            draw_rect_gl(x, y, 2, 2, color);
            drawn++;
            if (drawn > MAX_STEPS)
                break;
        }
        counter++;

        if (x == x2 && y == y2)
            break;

        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x += sx; }
        if (e2 <  dx) { err += dx; y += sy; }
    }
}

static void draw_grid_screen(int spacing_px)
{
    SDL_Color grid_col = {40, 40, 40, 255};

    for (int x = 0; x < g_off.width; x += spacing_px) {
        draw_rect_gl(x, 0, 1, g_off.height, grid_col);
    }
    for (int y = 0; y < g_off.height; y += spacing_px) {
        draw_rect_gl(0, y, g_off.width, 1, grid_col);
    }
}

static void draw_vertex_world(Vec2 p, SDL_Color col)
{
    int sx, sy;
    world_to_screen(p, &sx, &sy);

    int size = 4; // 4x4 pixel square
    draw_rect_gl(sx - size/2, sy - size/2, size, size, col);
}

static void draw_actor_icon(Vec2 pos, EnemyKind kind)
{
    int sx, sy;
    world_to_screen(pos, &sx, &sy);

    SDL_Color col;

    switch (kind) {
        case ENEMY_IMP:        col = COLOR_BAR_RED; break;
        default:               col = COLOR_LIGHTGRAY; break;
    }

    int size = 8; // 8x8 pixel square
    draw_rect_gl(sx - size/2, sy - size/2, size, size, col);
}

static void draw_player_icon(void)
{
    // Convert player world position → screen
    int sx, sy;
    Vec2 p = { player.pos.x, player.pos.z };
    world_to_screen(p, &sx, &sy);

    // Light blue color
    SDL_Color col = COLOR_BAR_BLUE;

    // Size of the icon (in pixels)
    int size = 8;

    draw_rect_gl(sx - size/2, sy - size/2, size, size, col);
}

// or use wurm cursor?
static void draw_editor_cursor(void)
{
    int mx, my;
    SDL_GetMouseState(&mx, &my);

    // If your engine uses SCALE (pixel scaling), apply it:
    mx /= SCALE;
    my /= SCALE;

    // Cursor size (in pixels)
    int size = 4;

    // Draw a simple square cursor
    draw_rect_gl(mx - size/2, my - size/2, size, size, COLOR_SPARK);
}

void Editor2D_Render(void)
{
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    // Clear offscreen (optional; gl_begin_frame already did)
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // 1) Grid
    draw_grid_screen(16); // 16px spacing for now

    // 2) Linedefs
    int count = World_GetNumLinedefs();
    const Linedef* lds = World_GetLinedefs();

    for (int i = 0; i < count; ++i) {
        const Linedef* ld = &lds[i];

        SDL_Color col;
        if (ld->back == NULL) {
            col = (SDL_Color){255, 80, 80, 255};   // one‑sided = red
        } else {
            col = (SDL_Color){80, 255, 80, 255};   // two‑sided = green
        }

        draw_line_world(ld->v1, ld->v2, col);
    }

    // 3) Draw vertices
    SDL_Color vcol = {200, 200, 255, 255};

    for (int i = 0; i < num_linedefs; i++) {
        const Linedef* ld = &lds[i];

        draw_vertex_world(ld->v1, vcol);
        draw_vertex_world(ld->v2, vcol);
    }

    // 4) Draw Actors
    for (int i = 0; i < num_actors; i++) {
        Vec2 pos = { actors[i].pos.x, actors[i].pos.z };
        draw_actor_icon(pos, actors[i].kind);
    }

    // 4.5) Draw Player
    draw_player_icon();

    // 4.6) Draw Editor Cursor
    draw_editor_cursor();

    // 5) Highlight selection
    if (g_editor_selection.type == EDITOR_SEL_LINEDEF &&
        g_editor_selection.index >= 0 &&
        g_editor_selection.index < count) {

    const Linedef* ld = &lds[g_editor_selection.index];
    SDL_Color yellow = {255, 255, 0, 128};
    draw_line_world(ld->v1, ld->v2, yellow);
    }

    if (g_editor_selection.type == EDITOR_SEL_VERTEX) {
        Vec2 v = World_GetVertices()[g_editor_selection.index];
        draw_vertex_world(v, COLOR_YELLOW);
    }

    if (g_editor_selection.type == EDITOR_SEL_ACTOR) {
        Actor* a = &actors[g_editor_selection.index];
        Vec2 pos = { a->pos.x, a->pos.z };
        draw_actor_icon(pos, ENEMY_IMP); // TODO
    }

    if (g_editor_tool == TOOL_CREATE_LINE && s_creating_line) {
        int mx, my;
        SDL_GetMouseState(&mx, &my);
        mx /= g_cfg.scale;
        my /= g_cfg.scale;

        Vec2 mouse_world = Editor2D_ScreenToWorld(mx, my);
        Vec2 start = World_GetVertices()[s_line_start_vertex];

        draw_line_world(start, mouse_world, COLOR_YELLOW);
    }

    const EdSector* secs = EditorSectors_GetAll();
    int scount = EditorSectors_GetCount();
    const Vec2* verts = World_GetVertices();

    SDL_Color col = { 80, 80, 255, 64 };    // TODO "fill the sector blue-ish" instead of re-colouring the Linedefs!

    for (int i = 0; i < scount; i++) {
        const EdLoop* L = &secs[i].loop;

        for (int j = 0; j < L->num_vertices; j++) {
            int a = L->vertices[j];
            int b = L->vertices[(j+1) % L->num_vertices];

            draw_line_world(verts[a], verts[b], col);
        }
    }

    // 6) Flush batch with your normal 2D shader
    float t = g_frame_time.ticks * 0.001f;
    float w = (float)g_off.width;
    float h = (float)g_off.height;

    batch_flush_gl(&rect_batch_gl,
                   g_programs[SHADER_BASIC],
                   0.0f, 0.0f,
                   t,
                   w, h);

    // Reset batch texture if you do that elsewhere
    rect_batch_gl.texture.id = g_white.id;
}

