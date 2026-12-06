
// OpenGL_batch.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_batch.h"

#define GLBATCH_MAGIC 0x8BADF00D
#define GLBATCH_CANARY1 0xCAFEBABE
#define GLBATCH_CANARY2 0xFEEDFACE

//BUG something wrote past the end of a buffer and smashed the GLBatch struct
//buffer overflow elsewhere in the engine.

bool gl_batch_init(GLBatch* b, size_t max_quads) {
    if (!b) return false;

    // Case A: this is a known, previously initialized batch → re-init
    if (b->magic == GLBATCH_MAGIC) {
        if (b->initialized) {
            // Check for overflow before freeing
            if (b->canary1 != GLBATCH_CANARY1 || b->canary2 != GLBATCH_CANARY2) {
                printf("🔥 Buffer overflow detected in GLBatch at %p (%s)\n",
                       (void*)b, b->debug_name ? b->debug_name : "unknown");
                abort();
            }
            gl_batch_free(b);
        }
        // If magic matches but initialized == false, we just reuse it
    }
    // Case B: magic is not ours → treat as fresh memory, don't read anything else

    // Now claim the memory
    memset(b, 0, sizeof(*b));

    b->initialized = true;
    b->magic       = GLBATCH_MAGIC;
    b->canary1     = GLBATCH_CANARY1;
    b->canary2     = GLBATCH_CANARY2;

    // Cap quads
    size_t max_quads_cap = (65535 / 6);
    if (max_quads > max_quads_cap) max_quads = max_quads_cap;
    b->max_quads = max_quads;

    // Allocate CPU buffers
    b->vertices = malloc(sizeof(GLVertex) * max_quads * 4);
    b->indices  = malloc(sizeof(GLIndex)  * max_quads * 6);

    if (!b->vertices || !b->indices) {
        free(b->vertices);
        free(b->indices);
        memset(b, 0, sizeof(*b));
        return false;
    }

    // Fill index buffer
    for (size_t i = 0; i < max_quads; ++i) {
        GLIndex base = (GLIndex)(i * 4);
        GLIndex idx  = (GLIndex)(i * 6);
        b->indices[idx+0] = base+0;
        b->indices[idx+1] = base+1;
        b->indices[idx+2] = base+2;
        b->indices[idx+3] = base+2;
        b->indices[idx+4] = base+3;
        b->indices[idx+5] = base+0;
    }

    // Create GL objects
    glGenVertexArrays(1, &b->vao);
    glBindVertexArray(b->vao);

    glGenBuffers(1, &b->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, b->vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(GLVertex) * max_quads * 4,
                 NULL, GL_DYNAMIC_DRAW);

    glGenBuffers(1, &b->ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b->ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 sizeof(GLIndex) * max_quads * 6,
                 b->indices, GL_STATIC_DRAW);

    glBindVertexArray(0);
    return true;
}

void gl_batch_free(GLBatch* b) {
    if (!b) return;

    if (!b->initialized || b->magic != GLBATCH_MAGIC)
        return;

    if (b->canary1 != GLBATCH_CANARY1 || b->canary2 != GLBATCH_CANARY2) {
        printf("🔥 Buffer overflow detected in GLBatch at %p (%s)\n",
               (void*)b, b->debug_name ? b->debug_name : "unknown");
        abort();
    }

    if (b->vbo) glDeleteBuffers(1, &b->vbo);
    if (b->ebo) glDeleteBuffers(1, &b->ebo);
    if (b->vao) glDeleteVertexArrays(1, &b->vao);

    free(b->vertices);
    free(b->indices);

    memset(b, 0, sizeof(*b));
}

void gl_batch_clear(GLBatch* b) { b->vertex_count = 0; b->index_count = 0; }

void gl_batch_add_quad(GLBatch* b,
                       float x, float y, float w, float h,
                       float u0, float v0, float u1, float v1,
                       float r, float g, float bl, float a)
{

    // TODO wrap all guards in a DEBUG only #def?
    if (!b) {
        fprintf(stderr, "❌ gl_batch_add_quad called with NULL batch pointer\n");
        return;
    }

    // Invalid pointer (very small address)
    if ((uintptr_t)b < 0x1000) {
        fprintf(stderr, "❌ gl_batch_add_quad called with INVALID POINTER b=%p\n", (void*)b);
        return;
    }

    // Not a GLBatch at all (magic wrong)
    if (b->magic != GLBATCH_MAGIC) {
        fprintf(stderr, "❌ gl_batch_add_quad called with NON-BATCH pointer b=%p (magic=%x)\n",
                (void*)b, b->magic);
        return;
    }

    // Uninitialized batch (magic OK but not ready)
    if (!b->initialized || !b->vertices) {
        fprintf(stderr,
                "❌ gl_batch_add_quad on UNINITIALIZED batch (%s) at %p\n",
                b->debug_name ? b->debug_name : "unknown",
                (void*)b);
        return;
    }

    // Hard capacity check
    if (b->vertex_count + 4 > b->max_quads * 4 ||
        b->index_count  + 6 > b->max_quads * 6)
    {
        fprintf(stderr,
                "🔥 Batch overflow in %s (verts=%zu, idx=%zu, max_quads=%zu) — quad DROPPED\n",
                b->debug_name ? b->debug_name : "unknown",
                b->vertex_count, b->index_count, b->max_quads);
        return;
    }

    // Write vertices
    size_t base = b->vertex_count;
    GLVertex* v = b->vertices;

    v[base+0] = (GLVertex){ x,     y,     r,g,bl,a, u0, v0 };
    v[base+1] = (GLVertex){ x + w, y,     r,g,bl,a, u1, v0 };
    v[base+2] = (GLVertex){ x + w, y + h, r,g,bl,a, u1, v1 };
    v[base+3] = (GLVertex){ x,     y + h, r,g,bl,a, u0, v1 };

    b->vertex_count += 4;
    b->index_count  += 6;
}

void gl_batch_add_rotated_quad(GLBatch* b,
                               float x, float y, float w, float h,
                               float u0, float v0, float u1, float v1,
                               float r, float g, float bl, float a,
                               float angle_deg)
{
    if (!b) return;

    // Detect uninitialized batch
    if (b->magic != GLBATCH_MAGIC || !b->initialized || !b->vertices) {
        fprintf(stderr,
                "❌ gl_batch_add_rotated_quad on UNINITIALIZED batch (%s) at %p\n",
                b->debug_name ? b->debug_name : "unknown",
                (void*)b);
        return;
    }

    // Hard capacity check — same as gl_batch_add_quad
    if (b->vertex_count + 4 > b->max_quads * 4 ||
        b->index_count  + 6 > b->max_quads * 6)
    {
        fprintf(stderr,
                "🔥 Batch overflow in %s (verts=%zu, idx=%zu, max_quads=%zu) — rotated quad DROPPED\n",
                b->debug_name ? b->debug_name : "unknown",
                b->vertex_count, b->index_count, b->max_quads);
        return;
    }

    float cx = x + w * 0.5f;
    float cy = y + h * 0.5f;
    float rad = angle_deg * (float)M_PI / 180.0f;
    float cosA = cosf(rad), sinA = sinf(rad);

    float verts[4][2] = {
        { x,     y     },
        { x + w, y     },
        { x + w, y + h },
        { x,     y + h }
    };

    float uvs[4][2] = {
        { u0, v0 },
        { u1, v0 },
        { u1, v1 },
        { u0, v1 }
    };

    size_t base = b->vertex_count;
    GLVertex* v = b->vertices + base;

    for (int i = 0; i < 4; i++) {
        float dx = verts[i][0] - cx;
        float dy = verts[i][1] - cy;
        float rx = cx + dx * cosA - dy * sinA;
        float ry = cy + dx * sinA + dy * cosA;
        v[i] = (GLVertex){ rx, ry, r, g, bl, a, uvs[i][0], uvs[i][1] };
    }

    b->vertex_count += 4;
    b->index_count  += 6;
}

void gl_batch_flush(GLBatch* b, GLuint program, GLuint tex_id,
                    float cam_x, float cam_y, float time_s, float res_x, float res_y) {

    if (b->vertex_count == 0) return;

    // 🔒 Defensive: skip if program is invalid
    if (program == 0) {
        // Optional: log once
        // SDL_Log("gl_batch_flush: program == 0, skipping draw");
        return;
    }

    glUseProgram(program);

    GLint u_cam   = glGetUniformLocation(program, "u_cam");
    GLint u_time  = glGetUniformLocation(program, "u_time");
    GLint u_res   = glGetUniformLocation(program, "u_resolution");
    if (u_cam>=0)  glUniform2f(u_cam, cam_x, cam_y);
    if (u_time>=0) glUniform1f(u_time, time_s);
    if (u_res>=0)  glUniform2f(u_res, res_x, res_y);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex_id);
    GLint u_tex = glGetUniformLocation(program, "u_tex");
    if (u_tex>=0) glUniform1i(u_tex, 0);

    glBindVertexArray(b->vao);

    glBindBuffer(GL_ARRAY_BUFFER, b->vbo);

    GLsizei stride = sizeof(GLVertex);

    GLint loc_pos   = glGetAttribLocation(program, "a_pos");
    GLint loc_color = glGetAttribLocation(program, "a_color");
    GLint loc_uv    = glGetAttribLocation(program, "a_uv");

    if (loc_pos >= 0) {
        glEnableVertexAttribArray(loc_pos);
        glVertexAttribPointer(loc_pos, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(GLVertex, x));
    }
    if (loc_color >= 0) {
        glEnableVertexAttribArray(loc_color);
        glVertexAttribPointer(loc_color, 4, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(GLVertex, r));
    }
    if (loc_uv >= 0) {
        glEnableVertexAttribArray(loc_uv);
        glVertexAttribPointer(loc_uv, 2, GL_FLOAT, GL_FALSE, stride, (void*)offsetof(GLVertex, u));
    }

    // Orphan then upload only used portion
    glBufferData(GL_ARRAY_BUFFER, sizeof(GLVertex) * b->vertex_count, NULL, GL_DYNAMIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(GLVertex) * b->vertex_count, b->vertices);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b->ebo);
    glDrawElements(GL_TRIANGLES, (GLsizei)b->index_count, GL_UNSIGNED_SHORT, (void*)0);

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);

    gl_batch_clear(b);
}

void gl_batch_add_gradient_quad(GLBatch* b,
                                float x, float y, float w, float h,
                                float u0, float v0, float u1, float v1,
                                SDL_Color c_tl,
                                SDL_Color c_tr,
                                SDL_Color c_bl,
                                SDL_Color c_br) {

    size_t quad_count = b->vertex_count / 4;
    if (quad_count >= b->max_quads) return;

    size_t base = b->vertex_count;
    GLVertex* v = b->vertices;

    // Convert SDL_Color to normalized floats
    float rtl = c_tl.r/255.0f, gtl = c_tl.g/255.0f, btl = c_tl.b/255.0f, atl = c_tl.a/255.0f;
    float rtr = c_tr.r/255.0f, gtr = c_tr.g/255.0f, btr = c_tr.b/255.0f, atr = c_tr.a/255.0f;
    float rbl = c_bl.r/255.0f, gbl = c_bl.g/255.0f, bbl = c_bl.b/255.0f, abl = c_bl.a/255.0f;
    float rbr = c_br.r/255.0f, gbr = c_br.g/255.0f, bbr = c_br.b/255.0f, abr = c_br.a/255.0f;

    v[base+0] = (GLVertex){ x,   y,   rtl,gtl,btl,atl, u0, v0 }; // top-left
    v[base+1] = (GLVertex){ x+w, y,   rtr,gtr,btr,atr, u1, v0 }; // top-right
    v[base+2] = (GLVertex){ x+w, y+h, rbr,gbr,bbr,abr, u1, v1 }; // bottom-right
    v[base+3] = (GLVertex){ x,   y+h, rbl,gbl,bbl,abl, u0, v1 }; // bottom-left

    b->vertex_count += 4;
    b->index_count  += 6;
}
