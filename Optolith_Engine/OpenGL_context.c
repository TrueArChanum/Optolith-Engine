
//  OpenGL_context.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_context.h"
#include "OpenGL_batch.h"
#include "OpenGL_offscreen.h"
#include "OpenGL_texture.h"
#include "OpenGL_init.h"
#include "OpenGL_shaders.h"
#include "SDL_colors.h"
#include "frame_time.h"

#include "sprite_renderer.h" // TODO move/refactor render_cursor_gl()

// NOTE: cursor_sprite is inside this Atlas
const int FOOD_ATLAS_STRIDE = 128;
const int FOOD_ATLAS_PAD    = 16;
const int FOOD_ATLAS_COLS   = 4;
const int FOOD_ATLAS_ROWS   = 4;

// Aggregate initialization with a zero initializer
RendererContext g_ctx = {0};
GLTexture starter_background_gl;

// NOTE: OpenGL. Global: a simple screen-space quad VAO/VBO/EBO
static GLuint g_presentVAO = 0;
static GLuint g_presentVBO = 0;
static GLuint g_presentEBO = 0;

// Cached uniforms for the current post program
static GLuint g_cached_post_prog = 0;
static GLint  g_u_cam  = -1;
static GLint  g_u_res  = -1;
static GLint  g_u_tex  = -1;
static GLint  g_u_time = -1;
static GLint  g_u_crt_progress = -1;
// NOTE: Global Cache
float g_crt_progress = -1.0f;

static void init_present_quad_if_needed() {
    if (g_presentVAO) return;

    // NDC quad covering full window (-1..1), with UV 0..1
    float verts[] = {
    //   x   y  r g b a   u v
        -1, -1, 1,1,1,1,  0,0,
         1, -1, 1,1,1,1,  1,0,
         1,  1, 1,1,1,1,  1,1,
        -1,  1, 1,1,1,1,  0,1,
    };
    GLIndex idx[] = {0,1,2, 2,3,0};

    glGenVertexArrays(1, &g_presentVAO);
    glBindVertexArray(g_presentVAO);

    glGenBuffers(1, &g_presentVBO);
    glBindBuffer(GL_ARRAY_BUFFER, g_presentVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    glGenBuffers(1, &g_presentEBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, g_presentEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(idx), idx, GL_STATIC_DRAW);

    // Configure vertex attributes once (locations are fixed via glBindAttribLocation)
    GLsizei stride = sizeof(float) * 8;

    // layout(location = 0) a_pos
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)(0));

    // layout(location = 1) a_color
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float)*2));

    // layout(location = 2) a_uv
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(sizeof(float)*6));

    glBindVertexArray(0);
}

void gl_begin_frame(void) {

    init_present_quad_if_needed();
    gl_offscreen_bind(&g_off);
    glViewport(0, 0, g_off.width, g_off.height);

    glClearColor(0, 0, 0, 1);

    if (g_cfg.use_depth) {
        // 2.5D mode
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    } else {
        // 2D mode
        glDisable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glClear(GL_COLOR_BUFFER_BIT);
    }
}

void gl_end_frame() {
    gl_offscreen_unbind();

    int winW = g_app.width * SCALE;
    int winH = g_app.height * SCALE;
    glViewport(0, 0, winW, winH);

    GLuint prog = g_programs[g_post_shader_override];

    // 🔒 Defensive: ensure prog is valid
    if (prog == 0) {
        // SDL_Log("gl_end_frame: post shader program == 0, skipping present");
        SDL_GL_SwapWindow(g_app.window);
        return;
    }

    glUseProgram(prog);

    // Cache uniform locations per program
    if (prog != g_cached_post_prog) {
        g_cached_post_prog = prog;
        g_u_cam  = glGetUniformLocation(prog, "u_cam");
        g_u_res  = glGetUniformLocation(prog, "u_resolution");
        g_u_tex  = glGetUniformLocation(prog, "u_tex");
        g_u_time = glGetUniformLocation(prog, "u_time");
        g_u_crt_progress = glGetUniformLocation(prog, "u_progress");
    }

    if (g_u_cam  >= 0) glUniform2f(g_u_cam, 0.0f, 0.0f);
    if (g_u_res  >= 0) glUniform2f(g_u_res, (float)winW, (float)winH);
    if (g_u_tex  >= 0) glUniform1i(g_u_tex, 0);
    if (g_u_time >= 0) glUniform1f(g_u_time, g_frame_time.ticks * 0.001f);

    // 🔥 Drive CRT collapse shader
    if (g_post_shader_override == SHADER_CRT_COLLAPSE &&
        g_u_crt_progress >= 0 && g_crt_progress >= 0.0f) {
        glUniform1f(g_u_crt_progress, g_crt_progress);
        }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_off.color.id);

    glBindVertexArray(g_presentVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, (void*)0);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    SDL_GL_SwapWindow(g_app.window);
}

void draw_rect_gl(int x, int y, int w, int h, SDL_Color color) {
    batch_add_quad_gl(&rect_batch_gl,
                      (float)x, (float)y,
                      (float)w, (float)h,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      color);
}

// NOTE: used in Death Metzler
void draw_textured_rect_gl(GLuint tex, int x, int y, int w, int h, SDL_Color color)
{
    // Set the batch texture
    rect_batch_gl.texture.id = tex;

    // Add quad with full UVs
    batch_add_quad_gl(&rect_batch_gl,
                      (float)x, (float)y,
                      (float)w, (float)h,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      color);
}

// NOTE: Draw Text
TextCacheEntry text_cache[MAX_TEXT_CACHE];
int cache_index = 0;

static TextCacheEntry* find_text_cache(const char* msg) {
    for (int i = 0; i < MAX_TEXT_CACHE; ++i) {
        if (text_cache[i].valid &&
            strcmp(text_cache[i].text, msg) == 0) {
            return &text_cache[i];
            }
    }
    return NULL;
}

static TextCacheEntry* create_text_cache(const char* msg) {
    const int shadow_offset = 1;

    SDL_Color shadow_color = {0,0,0,255};
    SDL_Color white_color  = {255,255,255,255};

    SDL_Surface* shadow_surf = TTF_RenderUTF8_Blended(default_font, msg, shadow_color);
    SDL_Surface* text_surf   = TTF_RenderUTF8_Blended(default_font, msg, white_color);
    if (!shadow_surf || !text_surf) {
        if (shadow_surf) SDL_FreeSurface(shadow_surf);
        if (text_surf) SDL_FreeSurface(text_surf);
        return NULL;
    }

    int w = text_surf->w + shadow_offset;
    int h = text_surf->h + shadow_offset;

    SDL_Surface* combined = SDL_CreateRGBSurface(
        0, w, h, 32,
        0x000000FF,
        0x0000FF00,
        0x00FF0000,
        0xFF000000
    );

    SDL_Rect shadow_pos = {shadow_offset, shadow_offset, 0, 0};
    SDL_Rect text_pos   = {0, 0, 0, 0};
    SDL_BlitSurface(shadow_surf, NULL, combined, &shadow_pos);
    SDL_BlitSurface(text_surf,   NULL, combined, &text_pos);

    GLTexture gltex = {0};
    glGenTextures(1, &gltex.id);
    glBindTexture(GL_TEXTURE_2D, gltex.id);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                 combined->w, combined->h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, combined->pixels);

    glBindTexture(GL_TEXTURE_2D, 0);
    gltex.width  = combined->w;
    gltex.height = combined->h;

    SDL_FreeSurface(shadow_surf);
    SDL_FreeSurface(text_surf);
    SDL_FreeSurface(combined);

    TextCacheEntry* entry = &text_cache[cache_index];
    cache_index = (cache_index + 1) % MAX_TEXT_CACHE;

    if (entry->valid && entry->gltex.id) {
        glDeleteTextures(1, &entry->gltex.id);
    }

    strncpy(entry->text, msg, sizeof(entry->text) - 1);
    entry->text[sizeof(entry->text) - 1] = '\0';
    entry->gltex = gltex;
    entry->w = gltex.width;
    entry->h = gltex.height;
    entry->valid = true;

    return entry;
}

static TextBatchSlot g_text_slots[MAX_TEXT_BATCHES];
static uint32_t g_text_tick = 0;

static SpriteBatchGL* get_text_batch(GLuint tex_id) {
    g_text_tick++;

    // 1) Find existing batch for this texture
    for (int i = 0; i < MAX_TEXT_BATCHES; ++i) {
        if (g_text_slots[i].in_use && g_text_slots[i].tex_id == tex_id) {
            g_text_slots[i].stamp = g_text_tick;
            return &g_text_slots[i].sb;
        }
    }

    // 2) Find a free slot
    for (int i = 0; i < MAX_TEXT_BATCHES; ++i) {
        if (!g_text_slots[i].in_use) {
            batch_init_gl(&g_text_slots[i].sb, (GLTexture){ .id = tex_id }, MAX_QUADS_PER_BATCH);
            g_text_slots[i].sb.batch.debug_name = "text_lru_batch";
            g_text_slots[i].tex_id = tex_id;
            g_text_slots[i].stamp  = g_text_tick;
            g_text_slots[i].in_use = true;
            return &g_text_slots[i].sb;
        }
    }

    // 3) Recycle least-recently-used slot
    int lru = 0;
    uint32_t best = g_text_slots[0].stamp;
    for (int i = 1; i < MAX_TEXT_BATCHES; ++i) {
        if (g_text_slots[i].stamp < best) { best = g_text_slots[i].stamp; lru = i; }
    }

    // Free GL + CPU buffers of the old batch, then reinit for the new texture
    batch_free_gl(&g_text_slots[lru].sb);
    batch_init_gl(&g_text_slots[lru].sb, (GLTexture){ .id = tex_id }, MAX_QUADS_PER_BATCH);
    g_text_slots[lru].sb.batch.debug_name = "text_lru_batch";
    g_text_slots[lru].tex_id = tex_id;
    g_text_slots[lru].stamp  = g_text_tick;
    g_text_slots[lru].in_use = true;
    return &g_text_slots[lru].sb;
}

void draw_text_gl(const char* msg, int x, int y, SDL_Color color) {
    if (!msg || !*msg || !default_font) return;

    TextCacheEntry* cached = find_text_cache(msg);
    if (!cached) {
        cached = create_text_cache(msg);
        if (!cached) return;
    }

    SpriteBatchGL* batch = get_text_batch(cached->gltex.id);
    if (!batch) return;

    batch_add_quad_gl(batch,
                      (float)x, (float)y,
                      (float)cached->w, (float)cached->h,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      color);   // <-- tint here
}

void draw_text_bigger_gl(const char* msg, int x, int y, SDL_Color color) {
    if (!msg || !*msg || !default_font) return;

    TextCacheEntry* cached = find_text_cache(msg);
    if (!cached) {
        cached = create_text_cache(msg);
        if (!cached) return;
    }

    SpriteBatchGL* batch = get_text_batch(cached->gltex.id);
    if (!batch) return;

    batch_add_quad_gl(batch,
                      (float)x, (float)y,
                      (float)cached->w * TEXT_SCALE_BIG,
                      (float)cached->h * TEXT_SCALE_BIG,
                      0.0f, 0.0f, 1.0f, 1.0f,
                      color);
}

int measure_text_width(const char* msg) {
    if (!msg || !*msg || !default_font)
        return 0;

    // Check cache
    TextCacheEntry* cached = find_text_cache(msg);
    if (cached)
        return cached->w;

    // Create and KEEP the cache entry
    TextCacheEntry* temp = create_text_cache(msg);
    if (!temp)
        return 0;

    return temp->w;
}

void flush_text_batches(GLuint program,
                        float cam_x, float cam_y,
                        float time_s, float resx, float resy) {

    for (int i = 0; i < MAX_TEXT_BATCHES; ++i) {
        if (!g_text_slots[i].in_use) continue;

        if (program != 0 && g_text_slots[i].sb.batch.vertex_count > 0) {
            batch_flush_gl(&g_text_slots[i].sb, program,
                           cam_x, cam_y, time_s, resx, resy);
        }

        batch_clear_gl(&g_text_slots[i].sb);
    }
}

void clear_text_batches(void) {
    for (int i = 0; i < MAX_TEXT_BATCHES; ++i) {
        if (!g_text_slots[i].in_use) continue;
        batch_free_gl(&g_text_slots[i].sb);
        g_text_slots[i].in_use = false;
        g_text_slots[i].tex_id = 0;
        g_text_slots[i].stamp  = 0;
    }
}

void clear_text_cache(void) {
    for (int i = 0; i < MAX_TEXT_CACHE; ++i) {
        if (text_cache[i].valid && text_cache[i].gltex.id) {
            glDeleteTextures(1, &text_cache[i].gltex.id);
            text_cache[i].gltex.id = 0;
        }
        text_cache[i].valid = false;
    }
    cache_index = 0;
}

// HYPERWURM Cursor TODO merge with main_game Cursor
static void get_cursor_uv(float *u0, float *v0,
                          float *u1, float *v1) {

    const int row = 2;
    const int col = 2;

    const int stride = FOOD_ATLAS_STRIDE;
    const int pad    = 4; // HACK was 16

    float atlasW = (float)(stride * FOOD_ATLAS_COLS);
    float atlasH = (float)(stride * FOOD_ATLAS_ROWS);

    float px0 = (float)(col * stride + pad);
    float py0 = (float)(row * stride + pad);
    float px1 = (float)(col * stride + stride - pad);
    float py1 = (float)(row * stride + stride - pad);

    *u0 = px0 / atlasW;
    *v0 = py0 / atlasH;
    *u1 = px1 / atlasW;
    *v1 = py1 / atlasH;
}

void render_cursor_gl_wurm(void) {

    if (!tex_symbols.id) return;

    int mouse_x, mouse_y;
    SDL_GetMouseState(&mouse_x, &mouse_y);
    mouse_x /= SCALE;
    mouse_y /= SCALE;

    float u0, v0, u1, v1;
    get_cursor_uv(&u0, &v0, &u1, &v1);

    float sz = TILE_SIZE;   // HACK

    batch_add_rotated_quad_gl(&wurm_food_batch_gl,
                              (float)mouse_x,
                              (float)mouse_y,
                              sz, sz,
                              u0, v0, u1, v1,
                              COLOR_WHITE,
                              135.0f);
}

// main_game Cursor
void render_cursor_gl(void) {

    float u0, v0, u1, v1;
    GLTexture tex;
    float size;

    if (!get_main_cursor_uv(&tex, &u0, &v0, &u1, &v1, &size))
        return;

    // ✔️ assign the atlas texture to the cursor batch
    cursor_batch_gl.texture = tex;

    int mx, my;
    SDL_GetMouseState(&mx, &my);
    mx /= SCALE;
    my /= SCALE;

    batch_add_rotated_quad_gl(&cursor_batch_gl,
                              (float)mx, (float)my,
                              size, size,
                              u0, v0, u1, v1,
                              COLOR_WHITE,
                              135.0f);
}


// SHADER_LAZER & SHADER_LIGHTNING
// 🔥 Lazer is 100% screen‑space
void render_lazer(Vec2f start, Vec2f end, float thickness, Vec3f color) {
    GLuint prog = g_programs[SHADER_LAZER];
    glUseProgram(prog);

    float res_w = (float)g_off.width;
    float res_h = (float)g_off.height;

    // uniforms
    glUniform2f(glGetUniformLocation(prog, "u_resolution"),
                res_w, res_h);

    // 🔁 HACK: flip Y (world-space is Y-down, shader is Y-up)
    float start_y = res_h - start.y;
    float end_y   = res_h - end.y;

    glUniform2f(glGetUniformLocation(prog, "u_start"), start.x, start_y);
    glUniform2f(glGetUniformLocation(prog, "u_end"),   end.x,   end_y);

    float time_sec = g_frame_time.ticks * 0.001f;
    glUniform1f(glGetUniformLocation(prog, "u_time"), time_sec);
    glUniform1f(glGetUniformLocation(prog, "u_thickness"), thickness);
    glUniform3f(glGetUniformLocation(prog, "u_color"),
                color.r, color.g, color.b);

    // 🔒 Save previous blend state (desktop only)
    #ifndef __EMSCRIPTEN__
    GLboolean wasBlendEnabled;
    GLint oldSrc, oldDst;
    glGetBooleanv(GL_BLEND, &wasBlendEnabled);
    glGetIntegerv(GL_BLEND_SRC, &oldSrc);
    glGetIntegerv(GL_BLEND_DST, &oldDst);
    #endif

    // 🔥 Additive blending for the beam
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    // draw fullscreen quad
    glBindVertexArray(g_presentVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
    glBindVertexArray(0);

    // 🔙 Restore previous blend state (desktop only)
    #ifndef __EMSCRIPTEN__
    glBlendFunc(oldSrc, oldDst);
    if (!wasBlendEnabled) glDisable(GL_BLEND);
    #endif

    glUseProgram(0);
}

// ⚡ Lightning expects u_start and u_end in screen‑space pixels
void render_lightning(Vec2f start, Vec2f end, float thickness, Vec3f color) {
    GLuint prog = g_programs[SHADER_LIGHTNING];
    glUseProgram(prog);

    float res_w = (float)g_off.width;
    float res_h = (float)g_off.height;

    glUniform2f(glGetUniformLocation(prog, "u_resolution"),
                res_w, res_h);

    // 🔁 HACK: flip Y (world-space is Y-down, shader is Y-up)
    float start_y = res_h - start.y;
    float end_y   = res_h - end.y;

    glUniform2f(glGetUniformLocation(prog, "u_start"), start.x, start_y);
    glUniform2f(glGetUniformLocation(prog, "u_end"),   end.x,   end_y);

    float time_sec = g_frame_time.ticks * 0.001f;
    glUniform1f(glGetUniformLocation(prog, "u_time"), time_sec);
    glUniform1f(glGetUniformLocation(prog, "u_thickness"), thickness);
    glUniform3f(glGetUniformLocation(prog, "u_color"),
                color.r, color.g, color.b);

    // 🔒 Save previous blend state (desktop only)
    #ifndef __EMSCRIPTEN__
    GLboolean wasBlendEnabled;
    GLint oldSrc, oldDst;
    glGetBooleanv(GL_BLEND, &wasBlendEnabled);
    glGetIntegerv(GL_BLEND_SRC, &oldSrc);
    glGetIntegerv(GL_BLEND_DST, &oldDst);
    #endif

    // 🔥 Additive for the beam
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    glBindVertexArray(g_presentVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
    glBindVertexArray(0);

    // 🔙 Restore previous blend state (desktop only)
    #ifndef __EMSCRIPTEN__
    glBlendFunc(oldSrc, oldDst);
    if (!wasBlendEnabled) glDisable(GL_BLEND);
    #endif

    glUseProgram(0);
}
