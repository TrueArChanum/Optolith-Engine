
// OpenGL_init.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include <SDL2/SDL.h>
#include "OpenGL_init.h"

#include <SDL2/SDL_image.h> // for the icon...

bool gl_init(GLApp* app, const char* title, int width, int height, int scale) {
    if (!app) return false;
    app->width  = width;
    app->height = height;

    // Request modern core profile first
    #ifndef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    #else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    #endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

    app->window = SDL_CreateWindow(title,
                                   SDL_WINDOWPOS_CENTERED,
                                   SDL_WINDOWPOS_CENTERED,
                                   width * scale, height * scale,
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    if (!app->window) {
        SDL_Log("❌ SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    // ⭐ Set window icon ⭐
    SDL_Surface* icon = IMG_Load("icon.png");
    if (icon) {
        SDL_SetWindowIcon(app->window, icon);
        SDL_FreeSurface(icon);
    }

    // ⭐ FULLSCREEN BORDERLESS MODE ⭐
    SDL_SetWindowFullscreen(app->window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    SDL_SetWindowBordered(app->window, SDL_FALSE);

    // Capture keyboard so ESC always works
    SDL_SetHint(SDL_HINT_GRAB_KEYBOARD, "1");
    SDL_SetWindowGrab(app->window, SDL_TRUE);

    // Hide mouse cursor
    SDL_ShowCursor(SDL_DISABLE);

    // Create GL context
    app->ctx = SDL_GL_CreateContext(app->window);
    if (!app->ctx) {
        SDL_Log("⚠️ Core profile context failed, retrying with 2.1 compatibility…");
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);

        app->ctx = SDL_GL_CreateContext(app->window);
        if (!app->ctx) {
            SDL_Log("❌ SDL_GL_CreateContext failed: %s", SDL_GetError());
            return false;
        }
    }

    SDL_GL_SetSwapInterval(1); // vsync

    #ifndef __EMSCRIPTEN__
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        SDL_Log("❌ GLEW init failed: %s", glewGetErrorString(err));
        return false;
    }
    #endif

    // Log GL environment
    printf("🍷 GL context created\n");
    printf("🍷 GL version: %s\n", glGetString(GL_VERSION));
    printf("🍷 GLSL version: %s\n", glGetString(GL_SHADING_LANGUAGE_VERSION));
    printf("🍷 Vendor: %s\n", glGetString(GL_VENDOR));
    printf("🍷 Renderer: %s\n", glGetString(GL_RENDERER));

    // Global state
    int drawable_w, drawable_h;
    SDL_GL_GetDrawableSize(app->window, &drawable_w, &drawable_h);
    glViewport(0, 0, drawable_w, drawable_h);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

void gl_shutdown(GLApp* app) {
    if (!app) return;
    SDL_GL_DeleteContext(app->ctx);
    SDL_DestroyWindow(app->window);
}

GLuint compile_shader(GLenum type, const char* src) {
    if (!src) {
        SDL_Log("❌ compile_shader: src is NULL");
        return 0;
    }

    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);

    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);

    GLint logLen = 0;
    glGetShaderiv(s, GL_INFO_LOG_LENGTH, &logLen);
    if (logLen > 1) {
        char* log = malloc(logLen);
        glGetShaderInfoLog(s, logLen, NULL, log);
        SDL_Log("Shader compile log (%s):\n%s",
                (type == GL_VERTEX_SHADER ? "VERT" : "FRAG"), log);
        free(log);
    }

    if (!ok) {
        SDL_Log("❌ Shader compile failed (%s)",
                (type == GL_VERTEX_SHADER ? "VERT" : "FRAG"));
        glDeleteShader(s);
        return 0;
    }

    return s;
}

GLuint link_program(const char* vs_src, const char* fs_src,
                    const char* a0, const char* a1, const char* a2) {

    GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src);
    if (!vs) {
        SDL_Log("❌ Vertex shader failed to compile");
        return 0;
    }

    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
    if (!fs) {
        SDL_Log("❌ Fragment shader failed to compile");
        glDeleteShader(vs);
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);

    // Bind attributes only if provided
    if (a0) glBindAttribLocation(prog, 0, a0);
    if (a1) glBindAttribLocation(prog, 1, a1);
    if (a2) glBindAttribLocation(prog, 2, a2);

    // Clear GL errors
    while (glGetError() != GL_NO_ERROR) {}

    glLinkProgram(prog);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);

    // If link failed, print full log
    if (!ok) {
        GLint logLen = 0;
        glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &logLen);

        if (logLen > 1) {
            char* log = malloc(logLen);
            glGetProgramInfoLog(prog, logLen, NULL, log);
            SDL_Log("❌ Shader link error:\n%s", log);
            free(log);
        } else {
            SDL_Log("❌ Shader link failed (no log available)");
        }

        glDeleteProgram(prog);
        glDeleteShader(vs);
        glDeleteShader(fs);
        return 0;
    }

    // Clean up shaders
    glDeleteShader(vs);
    glDeleteShader(fs);

    return prog;
}
