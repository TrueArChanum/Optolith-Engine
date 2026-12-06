// SPDX-License-Identifier: LicenseRef-proprietary-license
/*
 *
 * Copyright (c) 2025-2026 "Whyvna Züafgre" a.k.a. "ArChanum" or "TrueArChanum"
 * This file is part of Optolith Engine / Hyperwurm is back!
 *
 * Proprietary License Notice
 * ----------------------
 *
 * This source code is proprietary and confidential.
 * Unauthorized copying, modification, distribution, or use of this file,
 * via any medium, is strictly prohibited without prior written permission
 * from the author.
 *
 * Permission is granted to use this software in its compiled form only,
 * under the terms provided by the author. Access to the source code is
 * restricted and may not be shared or disclosed.
 *
 * All rights reserved.
 *
 * See LICENSE.txt for details.
 *
 * This project makes use of the following third‑party libraries:
 *
 * • SDL2, SDL_image, SDL_ttf, SDL_mixer
 * (licensed under zlib — see LICENSE.SDL2.txt)
 *
 * • Emscripten
 *  (licensed under MIT — see LICENSE.Emscripten.txt)
 *
 * • Electron
 *  (licensed under MIT — see LICENSE.Electron.txt)
 *
 * • GLEW
 *  (licensed under the BSD 3-Clause License — see LICENSE.GLEW.txt)
 *
 * ----------------------
 */
// Thanks to Microsoft Copilot for guidance during development and Grok for additional input.



/* BEGIN
(1) compile all .c files with gcc
(2) compile steam_wrapper.cpp with g++
(3) link EVERYTHING with g++
*/

/*
(1) 🪟 Windows + STEAM API

x86_64-w64-mingw32-gcc \
-O3 -flto=16 -DNDEBUG -march=x86-64-v2 -mtune=generic \
-fomit-frame-pointer -flto=auto \
-fdata-sections -ffunction-sections -Wl,--gc-sections \
-s \
-I/usr/x86_64-w64-mingw32/include/SDL2 \
-I./sdk/public \
-c wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c wurm_achievements.c \
asset_utils.c asset_loader_win32.c asset_packer_win32.c asset_manager.c math_utils.c WurmLeaderState.c

(2)

x86_64-w64-mingw32-g++ -c steam_wrapper.cpp -I./sdk/public

(3)

x86_64-w64-mingw32-g++ \
*.o \
-L/usr/x86_64-w64-mingw32/lib \
-lmingw32 -lSDL2main -lSDL2 \
-lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lopengl32 -lglew32 -lws2_32 -lm -llz4 \
-static-libgcc -static-libstdc++ \
-s \
-L./sdk/redistributable_bin/win64 \
-lsteam_api64 \
-o Hyperwurm.exe

*/


/*

(1) 🐧 Linux + STEAM API

gcc \
-O3 -flto -march=x86-64-v2 -mtune=generic \
-fomit-frame-pointer -flto=auto \
-fdata-sections -ffunction-sections -Wl,--gc-sections \
-s \
-I/usr/include/SDL2 \
-I./sdk/public \
-c wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c wurm_achievements.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c math_utils.c WurmLeaderState.c

(2)

g++ -c steam_wrapper.cpp -I./sdk/public

(3)

g++ \
*.o \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lGL -lGLEW -lm \
-L./sdk/redistributable_bin/linux64 \
-Wl,-rpath,'$ORIGIN' \
-lsteam_api \
-s \
-o Hyperwurm

END */





/*

🪟 Release WARNING without Steam API

x86_64-w64-mingw32-gcc \
-O3 -flto=16 -DNDEBUG -march=x86-64-v2 -mtune=generic \
-fomit-frame-pointer -flto=auto \
-fdata-sections -ffunction-sections -Wl,--gc-sections \
-s \
-I/usr/x86_64-w64-mingw32/include/SDL2 \
wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c  \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
asset_utils.c asset_loader_win32.c asset_packer_win32.c asset_manager.c math_utils.c \
-L/usr/x86_64-w64-mingw32/lib \
-lmingw32 -lSDL2main -lSDL2 \
-lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lopengl32 -lglew32 -lws2_32 -lm -llz4 \
-static-libgcc -static-libstdc++ \
-s \
-I./sdk/public \
-L./sdk/redistributable_bin/win64 \
-lsteam_api64 \
-o Hyperwurm.exe

*/



/* NOTE HTML5

emcc -O3 -flto \
wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c  \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c math_utils.c \
-s USE_SDL=2 \
-s USE_SDL_MIXER=2 \
-s USE_SDL_TTF=2 \
-s USE_SDL_IMAGE=2 \
-s SDL2_IMAGE_FORMATS='["png"]' \
-s MODULARIZE=1 \
-s EXPORT_NAME="createGameModule" \
-s MIN_WEBGL_VERSION=1 \
-s MAX_WEBGL_VERSION=1 \
-s ENVIRONMENT=web \
-s STACK_SIZE=2097152 \
-s INITIAL_MEMORY=536870912 \
-s WASM_BIGINT=1 \
-s ASYNCIFY=1 \
-s EXPORTED_RUNTIME_METHODS='["FS","UTF8ToString","ccall","HEAPU8"]' \
-s FILESYSTEM=1 \
--preload-file Assets.pak \
-o game/game.js



*/



/*

🐧 RELEASE

gcc \
-O3 -flto -march=x86-64-v2 -mtune=generic \
-fomit-frame-pointer -flto=auto \
-fdata-sections -ffunction-sections -Wl,--gc-sections \
-s \
wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c  \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c math_utils.c \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image -lm -lGL -lGLEW \
-I./sdk/public \
-L./sdk/redistributable_bin/linux64 \
-lsteam_api \
-o Hyperwurm

*/


/*

gcc \
-g -O1 \
-fsanitize=address,undefined,leak -fanalyzer \
-fstack-protector-strong -fno-omit-frame-pointer \
-D_FORTIFY_SOURCE=3 -D_GLIBCXX_ASSERTIONS \
-Wformat-signedness -Wdouble-promotion -Wlogical-op -Wduplicated-branches -Wall -Wextra -Werror \
-Wjump-misses-init -Wfloat-equal -Wshadow -Wduplicated-cond -Wnull-dereference \
-Wmissing-declarations -Wmissing-prototypes -Wpedantic -Wformat=2 -Wstrict-prototypes \
wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c  \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c math_utils.c \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image -lm -lGL -lGLEW -o Hyperwurm

*/


/*
emcc -O3 -flto \
wurm_main.c SDL.c SDL_colors.c game_init.c renderer_init.c GameStateManager.c \
InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c frame_time.c  \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c math_utils.c \
-s USE_SDL=2 -s USE_SDL_MIXER=2 -s USE_SDL_TTF=2 -s USE_SDL_IMAGE=2 \
-s SDL2_IMAGE_FORMATS='["png"]' \
-s MODULARIZE=1 -s EXPORT_NAME="createGameModule" \
-s MIN_WEBGL_VERSION=1 -s MAX_WEBGL_VERSION=1 \
-s ENVIRONMENT=web \
-s STACK_SIZE=2097152 \
-s INITIAL_MEMORY=536870912 \
-s AUDIO_WORKLET=1 -s WASM_WORKERS=1 \
-s USE_PTHREADS=1 -s PTHREAD_POOL_SIZE=4 \
-s WASM_BIGINT=1 \
-s ASYNCIFY=1 \
-s EXPORTED_RUNTIME_METHODS='["FS","UTF8ToString","ccall","HEAPU8"]' \
-s FILESYSTEM=1 \
-lidbfs.js \
--preload-file Assets.pak \
--preload-file best_wurm.txt@/persistent/best_wurm.txt \
-o game/game.js
*/

// 👿 -s STACK_SIZE=1048576 \ F***ing Stack-Overflow da** it.

// 🐧 Build the AppImage: npm run build
// 🪟 NSIS installer & Portable executable: npm run build -- --win
// ✅ Fix for Windows asset loading:
// Electron's preload.js originally returned raw file paths (e.g., C:\...),
// which don't work in browser APIs like <img src> or FontFace().
// We now use pathToFileURL() to convert paths to proper file:// URLs,
// ensuring fonts and images load correctly across platforms.
// NOTE: the linux appimage is a bit bigger now - whateva...
// extraResources includes assets/ and game/:
// These folders are now bundled outside the ASAR archive, meaning their full contents are duplicated in the final AppImage.



// wurm_main.c

#include "game_init.h"
#include "SDL.h"
#include "asset_packer.h"
#include "GameStateManager.h"
#include "frame_time.h"
#include "wurm_game.h"
#include "WurmMenuState.h"
#include "wurm_intro_state.h"
#include <time.h>
#include "steam_wrapper.h"

// for HACK Disable DPI scaling
#ifdef _WIN32
#include <windows.h>
#endif

const char *watermark =
"🎮 Hyperwurm is back! – Built by ArChanum with assistance of 📎 Copilot & 🤖 Grok – 2026";

static GameStateManager manager = { .top = -1 };

#ifdef __EMSCRIPTEN__
#define FRAME_DELAY_MS 0
#else
#define FRAME_DELAY_MS 16
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>

EM_JS(void, notify_quit, (), {
    try {
        window.close();
    } catch (e) {
        console.error('notify_quit failed:', e);
    }
});
#endif

static void launch_wurm_game(GameStateManager* gsm) {
    wurm_gsm = gsm;

    // Menu (under intro)
    push_state(gsm, create_wurm_menu_state());

    // Intro (runs first)
    push_state(gsm, create_wurm_intro_state());
}

static void main_loop(void) {
    // Update frame timer
    frame_time_begin();

    // Update + render current state
    tick_game_loop(&manager);

    // If stack empty → exit
    if (manager.top < 0) {
        #ifdef __EMSCRIPTEN__
        notify_quit();               // 🔔 tell JS/Electron to close
        emscripten_cancel_main_loop();
        #else
        // Native exit condition
        // (loop in main() will stop)
        #endif
    }
}

int main(int argc, char *argv[]) {

    printf("%s\n", watermark);

    /*
    // HACK to make Steam API work on Windows; NOTE: not needed anymore...
    #ifdef _WIN32
    SetDllDirectoryA(".");
    #endif
    */

    // HACK disables Windows DPI virtualization
    #if defined(_WIN32)
    SetProcessDPIAware();
    printf("🪟 DPI virtualization disabled \n");
    #endif

    // Steam API
    if (steam_init()) {
        printf("🚂 Steam initialized!\n");

    } else {
        printf("🚂 Steam init failed ❌ (running without Steam)\n");
    }

    /* TODO ..? or use: App → Steamworks Settings → DRM → Enable Steamworks DRM?
    if (!steam_init()) {
        printf("Steam is required to run this game.\n");
        return 1;
    }
    */

    // Asset packer mode
    if (argc == 3) {
        printf("📦 Packing assets: %s → %s\n", argv[1], argv[2]);
        pack_assets(argv[1], argv[2]);
        return 0;
    }

    if (!sdl_init("Optolith Engine", WINDOW_WIDTH, WINDOW_HEIGHT)) {
        printf("❌ SDL initialization failed.\n");
        return 1;
    }

    apply_main_game_config();

    srand((unsigned int)time(NULL));
    worldSeed = rand();
    init_world_rng(worldSeed);

    init_neat_for_wurm();

    preload_all_sounds();
    preload_all_music();

    game_init();

    // ⭐ Initialize state machine ONCE
    manager.top = -1;
    launch_wurm_game(&manager);
    init_game_loop(&manager);

    #ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(main_loop, 0, 1);
    #else
    // Native loop: run until state stack is empty
    while (manager.top >= 0) {
        main_loop();
        if (FRAME_DELAY_MS > 0) {
            SDL_Delay(FRAME_DELAY_MS);
        }
    }
    #endif

    steam_shutdown();
    sdl_shutdown();
    return 0;
}
