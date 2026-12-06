
// 🪓 Codename : "Death Metzler"

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */


/* 🐧

gcc \
-O3 -flto=16 -DNDEBUG -march=native \
-fsanitize=address,undefined,leak -fanalyzer \
-fstack-protector-strong -fno-omit-frame-pointer \
-D_FORTIFY_SOURCE=3 -D_GLIBCXX_ASSERTIONS \
-Wformat-signedness -Wdouble-promotion -Wlogical-op -Wduplicated-branches -Wall -Wextra \
-Wjump-misses-init -Wfloat-equal -Wshadow -Wduplicated-cond -Wnull-dereference \
-Wmissing-declarations -Wmissing-prototypes -Wpedantic -Wformat=2 -Wstrict-prototypes \
*.c \
-o Death_Metzler \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lGL -lGLEW -lm

*/

// metzler_main.c

#include "MetzlerGameState.h"
#include "GameStateManager.h"
#include "SDL.h"
#include "asset_packer.h"
#include "frame_time.h"
#include "game_init.h"
#include "math_utils.h"
#include <time.h>

static GameStateManager manager = { .top = -1 };

static void launch_metzler(GameStateManager* gsm)
{
    (void)gsm;
    GameStateInterface* metzler = create_metzler_game_state(&manager);
    push_state(&manager, metzler);

}

static void main_loop(void) {
    // Update frame timer
    frame_time_begin();

    // Update + render current state
    tick_game_loop(&manager);

    // If stack empty → exit
    if (manager.top < 0) {

    }
}

int main(int argc, char** argv)
{
    (void)argc; (void)argv;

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

    srand((unsigned int)time(NULL));
    worldSeed = rand();
    init_world_rng(worldSeed);

    preload_all_sounds();
    preload_all_music();

    game_init();

    apply_main_game_config();

    manager.top = -1;
    launch_metzler(&manager);
    init_game_loop(&manager);

    // 🔥
    while (manager.top >= 0) {
        main_loop();
    }

    sdl_shutdown();

    return 0;
}
