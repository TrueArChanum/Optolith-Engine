
// OpenGL_shaders.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "OpenGL_init.h"
#include "OpenGL_shaders.h"
#include "SDL.h"
#include "asset_loader.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// NOTE: These shaders use GLSL ES 1.00 compatibility (WebGL1 style).

ShaderID g_post_shader_override = SHADER_PRESENT;
GLuint g_programs[SHADER_COUNT] = {0};

// Enable this to load shaders from disk instead of Assets.pak
static bool g_dev_mode = false;   // set true for development overrides

// Load shader source from Assets.pak (preferred)
static char* load_shader_from_pack(const char* virtual_path) {
    if (!g_assets) {
        SDL_Log("❌ load_shader_from_pack: g_assets is NULL (Assets.pak not opened yet)");
        return NULL;
    }

    uint32_t size = 0;
    uint8_t* data = asset_load(g_assets, virtual_path, &size);
    if (!data) {
        SDL_Log("❌ Shader not found in Assets.pak: %s", virtual_path);
        return NULL;
    }

    char* src = malloc(size + 1);
    memcpy(src, data, size);
    src[size] = '\0';

    free(data);
    return src;
}

// Load shader source from disk (dev mode only)
static char* load_shader_from_disk(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;

    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);

    char* buf = malloc(len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }

    size_t read = fread(buf, 1, len, f);
    buf[read] = '\0';
    fclose(f);

    printf("📜 Loaded from disk: %s (%ld bytes)\n", path, len);
    return buf;
}

// Unified shader loader
static char* load_shader_source(const char* name) {
    char path[256];
    snprintf(path, sizeof(path), "shaders/%s", name);

    // 1) Dev mode: try disk first
    if (g_dev_mode) {
        char* disk = load_shader_from_disk(path);
        if (disk) return disk;
        SDL_Log("⚠️ Dev mode: disk shader missing, falling back to pack: %s", path);
    }

    // 2) Load from asset pack
    return load_shader_from_pack(path);
}

// Shader initialization
bool shaders_init(void) {

    // Load all shader sources
    char* basic_vert          = load_shader_source("basic.vert");
    char* basic_frag          = load_shader_source("basic.frag");
    char* ripple_frag         = load_shader_source("ripple.frag");
    char* darkness_frag       = load_shader_source("darkness.frag");
    char* tint_frag           = load_shader_source("tint.frag");
    char* present_vert        = load_shader_source("present.vert");
    char* water_frag          = load_shader_source("water.frag");
    char* water_vert          = load_shader_source("water.vert");
    char* color_vert          = load_shader_source("color.vert");
    char* color_frag          = load_shader_source("color.frag");
    char* crt_frag            = load_shader_source("scanline.frag");
    char* crt_vert            = load_shader_source("scanline.vert");
    char* wurm_glow_frag     = load_shader_source("wurm_glow.frag");
    char* food_frag           = load_shader_source("food_keycolor.frag");
    char* light_vert          = load_shader_source("light.vert");
    char* light_frag          = load_shader_source("light.frag");
    char* shadow_vert         = load_shader_source("shadow.vert");
    char* shadow_frag         = load_shader_source("shadow.frag");
    char* darkness_shaia_vert = load_shader_source("darkness_shaia.vert");
    char* darkness_shaia_frag = load_shader_source("darkness_shaia.frag");
    char* crt_collapse_vert   = load_shader_source("collapse.vert");
    char* crt_collapse_frag   = load_shader_source("collapse.frag");
    char* lazer_vert          = load_shader_source("lazer.vert");
    char* lazer_frag          = load_shader_source("lazer.frag");
    char* lightning_vert      = load_shader_source("lightning.vert");
    char* lightning_frag      = load_shader_source("lightning.frag");
    char* text_rainbow_vert   = load_shader_source("text_rainbow.vert");
    char* text_rainbow_frag   = load_shader_source("text_rainbow.frag");
    //NOTE Death Metzler
    char* mw_vert             = load_shader_source("metzler_world.vert");
    char* mw_frag             = load_shader_source("metzler_world.frag");
    char* sprite_vert_src     = load_shader_source("sprite.vert");
    char* sprite_frag_src     = load_shader_source("sprite.frag");


    // Validate
    if (!basic_vert || !basic_frag || !ripple_frag || !water_vert || !crt_vert ||
        !darkness_frag || !tint_frag || !present_vert || !water_frag || !crt_frag ||
        !wurm_glow_frag || !food_frag || !light_vert || !light_frag || !shadow_vert ||
        !shadow_frag || !lazer_vert || !lazer_frag || !lightning_vert || !lightning_frag ||
        !darkness_shaia_vert || !darkness_shaia_frag || !crt_collapse_vert || !crt_collapse_frag ||
        !mw_vert || !mw_frag || !sprite_vert_src || !sprite_frag_src ||
        !text_rainbow_vert || !text_rainbow_frag) {

        SDL_Log("❌ Missing shader sources");
    return false;
        }

        // Compile/link programs
        g_programs[SHADER_BASIC]          = link_program(basic_vert, basic_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_RIPPLE]         = link_program(basic_vert, ripple_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_DARKNESS]       = link_program(basic_vert, darkness_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_TINT]           = link_program(basic_vert, tint_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_PRESENT]        = link_program(present_vert, basic_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_WATER]          = link_program(water_vert, water_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_COLOR]          = link_program(color_vert, color_frag, "a_pos","a_color", NULL);
        g_programs[SHADER_CRT]            = link_program(crt_vert, crt_frag, "a_pos", NULL, "a_uv");
        g_programs[SHADER_WURM_GLOW]      = link_program(basic_vert, wurm_glow_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_FOOD]           = link_program(basic_vert, food_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_LIGHT]          = link_program(light_vert, light_frag, "a_pos", NULL, NULL);
        g_programs[SHADER_SHADOW]         = link_program(shadow_vert, shadow_frag, "a_pos", NULL, "a_uv");
        g_programs[SHADER_DARKNESS_SHAIA] = link_program(darkness_shaia_vert, darkness_shaia_frag, "a_pos", NULL, NULL);
        g_programs[SHADER_CRT_COLLAPSE]   = link_program(crt_collapse_vert, crt_collapse_frag, "a_pos", NULL, NULL);
        g_programs[SHADER_LAZER]          = link_program(lazer_vert, lazer_frag, "a_pos", NULL, NULL);
        g_programs[SHADER_LIGHTNING]      = link_program(lightning_vert, lightning_frag, "a_pos", NULL, NULL);
        g_programs[SHADER_BASIC]          = link_program(basic_vert, basic_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_TEXT_RAINBOW]   = link_program(text_rainbow_vert, text_rainbow_frag, "a_pos","a_color","a_uv");
        g_programs[SHADER_METZLER_WORLD]  = link_program(mw_vert, mw_frag, "a_pos", "a_uv", "a_light");
        g_programs[SHADER_SPRITE]         = link_program(sprite_vert_src, sprite_frag_src, "a_pos", "a_uv", "a_light");

        // Free sources
        free(basic_vert); free(basic_frag);
        free(ripple_frag); free(darkness_frag); free(tint_frag);
        free(present_vert); free(water_frag); free(water_vert);
        free(color_vert); free(color_frag);
        free(crt_vert); free(crt_frag);
        free(wurm_glow_frag); free(food_frag);
        free(light_vert); free(light_frag);
        free(shadow_vert); free(shadow_frag);
        free(darkness_shaia_vert); free(darkness_shaia_frag);
        free(crt_collapse_vert); free(crt_collapse_frag);
        free(lazer_vert); free(lazer_frag);
        free(lightning_vert); free(lightning_frag);
        free(text_rainbow_vert); free(text_rainbow_frag);
        free(mw_vert); free(mw_frag);
        free(sprite_vert_src); free(sprite_frag_src);

        // Verify
        for (int i = 0; i < SHADER_COUNT; i++) {
            if (!g_programs[i]) {
                SDL_Log("❌ Shader program %d failed to link", i);
                return false;
            }
        }

        printf("🍹 All shaders compiled and linked\n");
        return true;
}

void shaders_shutdown(void) {
    for (int i = 0; i < SHADER_COUNT; i++) {
        if (g_programs[i]) {
            glDeleteProgram(g_programs[i]);
            g_programs[i] = 0;
        }
    }
}

