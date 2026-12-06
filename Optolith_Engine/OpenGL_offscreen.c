
//  OpenGL_offscreen.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

// NOTE (WebGL1 Compatibility):
// WebGL1 does NOT support depth textures (e.g. GL_DEPTH_COMPONENT24).
// Using them causes INVALID_VALUE on texImage2D and prevents context startup.
// Therefore this module MUST use a depth RENDERBUFFER (GL_DEPTH_COMPONENT16)
// instead of a depth TEXTURE to remain WebGL1-safe.

#include "OpenGL_offscreen.h"
#include <stdbool.h>

GLOffscreen g_off = {0};

bool gl_offscreen_init(GLOffscreen* o, int width, int height) {
    o->width = width; o->height = height;

    // Create color texture
    glGenTextures(1, &o->color.id);
    glBindTexture(GL_TEXTURE_2D, o->color.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    o->color.width = width; o->color.height = height;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    // Create FBO and attach
    glGenFramebuffers(1, &o->fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, o->fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, o->color.id, 0);

    //BEGIN WebGL1 HACK
    // ⭐ WebGL1-safe depth buffer (renderbuffer)
    GLuint depth_rb;
    glGenRenderbuffers(1, &depth_rb);
    glBindRenderbuffer(GL_RENDERBUFFER, depth_rb);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16,
                          width, height);

    glFramebufferRenderbuffer(GL_FRAMEBUFFER,
                              GL_DEPTH_ATTACHMENT,
                              GL_RENDERBUFFER,
                              depth_rb);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return status == GL_FRAMEBUFFER_COMPLETE;
    //END WebGL1 HACK

    /*
    //BEGIN DEPTH BUFFER for 2.5D
    GLuint depth_tex;
    glGenTextures(1, &depth_tex);
    glBindTexture(GL_TEXTURE_2D, depth_tex);

    //BUG with WebGL1
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24,
                 width, height, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D,
                           depth_tex,
                           0);
    //END DEPTH BUFFER */

// WebGL1 HACK    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    return status == GL_FRAMEBUFFER_COMPLETE;
}

void gl_offscreen_bind(GLOffscreen* o) {
    glBindFramebuffer(GL_FRAMEBUFFER, o->fbo);
    glViewport(0, 0, o->width, o->height);
}

void gl_offscreen_unbind(void) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void gl_offscreen_free(GLOffscreen* o) {
    if (o->fbo) glDeleteFramebuffers(1, &o->fbo);
    if (o->color.id) glDeleteTextures(1, &o->color.id);
    *o = (GLOffscreen){0};
}

void gl_offscreen_resize(GLOffscreen* o, int width, int height) {
    // Destroy old FBO + texture
    gl_offscreen_free(o);

    // Create new one with updated size
    gl_offscreen_init(o, width, height);
}

