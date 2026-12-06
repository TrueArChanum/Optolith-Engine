// SPDX-License-Identifier: LicenseRef-proprietary-license
/*
 *
 * Copyright (c) 2025 & 2026 "Whyvna Züafgre" a.k.a. "ArChanum" or "TrueArChanum"
 * This file is part of Optolith.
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
 * • GLEW
 *  (licensed under the BSD 3-Clause License — see LICENSE.GLEW.txt)
 *
 * • LZ4
 *  (licensed under the BSD 3-Clause License — see LICENSES.LZ4.txt)
 *
 * ----------------------
 */
// Thanks to Microsoft Copilot for guidance during development and Grok for additional input.


// 🪟 HACK sudo pacman -S mingw-w64-gcc mingw-w64-crt mingw-w64-headers
//  /usr/x86_64-w64-mingw32/bin/

/* 🪛 🛠️ 🔧 SDL2 Dependency & DLL hell
sudo pacman -S git

git clone https://aur.archlinux.org/mingw-w64-pkg-config.git
cd mingw-w64-pkg-config
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-environment.git
cd mingw-w64-environment
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-configure.git
cd mingw-w64-configure
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-sdl2.git
cd mingw-w64-sdl2
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-sdl2_ttf.git
cd mingw-w64-sdl2_ttf
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-xz.git
cd mingw-w64-xz
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-zlib.git
cd mingw-w64-zlib
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libjpeg-turbo.git
cd mingw-w64-libjpeg-turbo
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libtiff.git
cd mingw-w64-libtiff
makepkg -si
cd ..

Fix: Import the missing GPG key; e.g.#  gpg --recv-keys 33EBBFC47B3DD87D
cd mingw-w64-libtiff
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libpng.git
cd mingw-w64-libpng
makepkg -si
cd ..

sudo pacman -S xmlto docbook-xsl imagemagick

git clone https://aur.archlinux.org/mingw-w64-make.git
cd mingw-w64-make
makepkg -si
cd ..

BEGIN BUG ERROR 404?
git clone https://aur.archlinux.org/mingw-w64-giflib.git
cd mingw-w64-giflib
makepkg -si
cd ..

search: "giflib 5.2.2.tar.gz"

rename to:
giflib-5.2.2.tar.gz
//Place it inside the mingw-w64-giflib/ folder next to the PKGBUILD.

Then run:
makepkg -si --skipchecksums
END

gpg --recv-keys F9C3D6BDB8232B5D

git clone https://aur.archlinux.org/mingw-w64-libwebp.git
cd mingw-w64-libwebp
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-sdl2_image.git
cd mingw-w64-sdl2_image
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libmodplug.git
cd mingw-w64-libmodplug
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-mpg123.git
cd mingw-w64-mpg123
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-cmake.git
cd mingw-w64-cmake
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libogg.git
cd mingw-w64-libogg
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-libvorbis.git
cd mingw-w64-libvorbis
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-flac.git
cd mingw-w64-flac
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-sdl2_mixer.git
cd mingw-w64-sdl2_mixer
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-glew.git
cd mingw-w64-glew
makepkg -si
cd ..

git clone https://aur.archlinux.org/mingw-w64-lz4.git
cd mingw-w64-lz4
makepkg -si
cd ..




🪟 DE-BUG
x86_64-w64-mingw32-gcc \
-fno-omit-frame-pointer -g -O1 -Wall -Wextra -Werror \
main.c ... \
-I/usr/x86_64-w64-mingw32/include/SDL2 \
-L/usr/x86_64-w64-mingw32/lib \
-lmingw32 -lSDL2main -lSDL2 \
-lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lopengl32 -lglew32 -lws2_32 -lm -llz4 \
-o Optolith.exe

OR
🪟 BETTER & FASTER 👻

x86_64-w64-mingw32-gcc \
-O3 -flto=16 -DNDEBUG -march=native \
-Wall -Wextra \
-I/usr/x86_64-w64-mingw32/include/SDL2 \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c renderer_init.c game_init.c game_loop.c HUD.c music.c boulder.c push.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c sprite_renderer.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c fade_system.c OpenGL_shaders.c \
frame_time.c SlotMachineGameState.c slot_machine.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c wurm_starter_menu.c WurmMenuState.c \
WurmOptionsState.c asset_utils.c asset_loader_win32.c asset_packer_win32.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
steam_wrapper_stub.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c \
-L/usr/x86_64-w64-mingw32/lib \
-lmingw32 -lSDL2main -lSDL2 \
-lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lopengl32 -lglew32 -lws2_32 -lm -llz4 \
-static-libgcc -static-libstdc++ \
-s \
-o Optolith.exe

// NOTE:
asset_loader.c          (POSIX)
asset_loader_win32.c    (Windows)
asset_packer.c          (POSIX)
asset_packer_win32.c    (Windows)

inside
/usr/x86_64-w64-mingw32/bin/

Optolith.exe
SDL2.dll
SDL2_ttf.dll
SDL2_image.dll
SDL2_mixer.dll
glew32.dll
zlib1.dll
libpng16-16.dll
libjpeg-8.dll
libwebp-7.dll
libwebdemux.dll
libssp-0.dll
libsharpyuv.dll






TEST "paranoid debug build"
-Wconversion -Wsign-conversion          over 9000x BUG ...ye...whateva...

TODO refactor: rules & memguard .c & .h;
Choose:
Option A — The data is dynamically allocated → remove const
Option B — The data is static / shared → keep const and do NOT free
-Wcast-qual                             9x annoying BUG
// NOTE ABOUT CONST:
//
// `const` on a pointer does NOT mean the object is permanent or cannot be freed.
// It ONLY means: "this function/pointer will not modify the object."
//
// - You can still free memory that was allocated dynamically.
// - You must NOT free string literals or static/global data (regardless of const).
// - Use `const` for read-only access (e.g. inspecting a fighter or weapon).
// - Use non-const when the function intends to modify the object.
//
// In short: `const` protects against accidental writes, not against freeing,
// replacing, or changing the object elsewhere.




🐧 DE-BUG

gcc \
-g -O1 \
-fsanitize=address,undefined,leak -fanalyzer \
-fstack-protector-strong -fno-omit-frame-pointer \
-D_FORTIFY_SOURCE=3 -D_GLIBCXX_ASSERTIONS \
-Wformat-signedness -Wdouble-promotion -Wlogical-op -Wduplicated-branches -Wall -Wextra -Werror \
-Wjump-misses-init -Wfloat-equal -Wshadow -Wduplicated-cond -Wnull-dereference -Wframe-larger-than=256000 \
-Wmissing-declarations -Wmissing-prototypes -Wpedantic -Wformat=2 -Wstrict-prototypes \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c game_init.c game_loop.c HUD.c music.c boulder.c push.c sprite_renderer.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
frame_time.c renderer_init.c fade_system.c SlotMachineGameState.c slot_machine.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
steam_wrapper_stub.c \
thirdparty/lz4/lz4.c -w \
thirdparty/lz4/lz4frame.c -w \
thirdparty/lz4/xxhash.c -w \
thirdparty/lz4/lz4hc.c -w \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image -lm -lGL -lGLEW -llz4 -o Optolith






// 🐧 HACK
Optolith.elf
libSDL2.so
libSDL2_image.so
libSDL2_mixer.so
libSDL2_ttf.so
libGLEW.so

gcc \
-fsanitize=address,undefined \
-fno-omit-frame-pointer -g -O1 \
-Wall -Wextra -Werror \
-Wl,-rpath,'$ORIGIN' \
main.c ... \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lm -lGL -lGLEW -llz4 \
-o Optolith

or FASTER 👻 🐧
NOTE: not portable — the binary may not run on older CPUs: -march=native



gcc \
-O3 -flto=16 -DNDEBUG -march=native \
-Wall -Wextra -Wunsafe-loop-optimizations -Wstrict-overflow \
-Wl,-rpath,'$ORIGIN' \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c game_init.c game_loop.c HUD.c music.c boulder.c push.c sprite_renderer.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
frame_time.c renderer_init.c fade_system.c SlotMachineGameState.c slot_machine.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
steam_wrapper_stub.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c \
-lSDL2 -lSDL2_mixer -lSDL2_ttf -lSDL2_image \
-lm -lGL -lGLEW -llz4 \
-s \
-o Optolith



🔎 Where do you get the .so files? Search&copy em:
ldconfig -p | grep SDL2

example:
/usr/lib/libSDL2.so
/usr/lib/libSDL2_image.so
/usr/lib/libSDL2_mixer.so
/usr/lib/libSDL2_ttf.so
/usr/lib/libGLEW.so

// NOTE: Linux binaries depend on the glibc version they were built with.
// Newer glibc cannot run on older systems!
*/



/* NOTE HTML5 🧾

 Python TEST for the web_build:

 python3 -m http.server 8642

 #open the game in browser
 http://localhost:8642

emcc -O3 -flto \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c game_init.c game_loop.c HUD.c music.c boulder.c push.c sprite_renderer.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
frame_time.c renderer_init.c fade_system.c SlotMachineGameState.c slot_machine.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
steam_wrapper_stub.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c \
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

/* NOTE Electron 🎇

emcc -O3 -flto \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c game_init.c game_loop.c HUD.c music.c boulder.c push.c sprite_renderer.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
frame_time.c renderer_init.c fade_system.c SlotMachineGameState.c slot_machine.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
steam_wrapper_stub.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c \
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






/* BEGIN STEAM API  TODO not tested yet....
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
-c \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c renderer_init.c game_init.c game_loop.c HUD.c music.c boulder.c push.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c sprite_renderer.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c fade_system.c OpenGL_shaders.c \
frame_time.c SlotMachineGameState.c slot_machine.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c wurm_starter_menu.c WurmMenuState.c \
WurmOptionsState.c asset_utils.c asset_loader_win32.c asset_packer_win32.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c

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
-o Optolith.exe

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
-c \
main.c SDL.c rules.c combat_menu.c chunk.c log.c ai.c render.c \
movement.c map.c terrain_types.c tile.c chunk_manager.c terrain_render.c SDL_colors.c \
monster_spawner.c input.c game_state.c xp_system.c hero_creation.c gold_system.c \
projectile.c menu_render.c equip_menu.c armour_menu.c dialog_box.c question_menu.c \
vendor_menu.c shop_menu.c item.c shop_data.c main_menu.c terrain_blending.c \
starting_menu.c game_init.c game_loop.c HUD.c music.c boulder.c push.c sprite_renderer.c \
day_night.c boss.c memguard.c math_utils.c monster.c magic.c affiliation.c \
effects.c sprite_draw.c camera.c GameStateManager.c StartMenuState.c MainGameState.c \
clanker_coin.c ClankerGameState.c GameOverState.c GameSession.c house.c house_editor.c \
stairs.c cave.c InputManager.c OpenGL_context.c OpenGL_init.c OpenGL_texture.c \
OpenGL_batch.c OpenGL_sprite_batch.c OpenGL_offscreen.c OpenGL_shaders.c \
frame_time.c renderer_init.c fade_system.c SlotMachineGameState.c slot_machine.c \
wurm_intro_state.c wurm_ready_state.c wurm_game_map.c neat.c NEATTrainingState.c password.c \
wurm_starter_menu.c WurmMenuState.c WurmOptionsState.c wurm_game.c WurmGameState.c \
wurm_achievements.c WurmLeaderState.c \
chess_game.c ChessGameState.c chess_render.c chess_ai.c chess_intro_state.c chess_network.c \
KingdomGameState.c kingdom_game.c minimap.c portrait.c shaia_map.c shaia_tile_renderer.c \
shaia_animations.c shaia_game.c shaia_gameover_state.c shaia_intro_state.c ShaiaGameState.c \
shaia_ai.c shaia_monster.c shaia_slopes.c shaia_attacks.c shaia_attack_data.c shaia_rules.c \
shaia_HUD.c LightSource.c LightingSystem.c ShadowSystem.c \
asset_utils.c asset_loader.c asset_packer.c asset_manager.c \
metzler_door.c metzler_materials.c metzler_triggers.c metzler_game.c metzler_physics.c \
metzler_weapons.c MetzlerGameState.c metzler_player.c metzler_world.c metzler_actors.c \
metzler_geometry.c metzler_render_sprites.c metzler_ai.c metzler_hud.c metzler_render_world.c \
metzler_animations.c metzler_lighting.c metzler_segs.c metzler_bsp.c \
metzler_sound_events.c metzler_map_loader.c metzler_collision.c metzler_mat4.c metzler_thinkers.c \
metzler_editor_rebuild.c metzler_editor_ops.c metzler_editor_ui.c metzler_editor_tools.c \
metzler_editor_2d.c MetzlerEditorState.c metzler_editor.c metzler_map_format.c \
metzler_editor_topology.c metzler_editor_sectors.c metzler_editor_sector_assign.c \
thirdparty/lz4/lz4.c thirdparty/lz4/lz4frame.c thirdparty/lz4/xxhash.c thirdparty/lz4/lz4hc.c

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
-o Optolith

END STEAM API

*/



// main.c   Version 0.32

#include "asset_packer.h"
#include "game_init.h"
#include "rules.h"
#include "chunk_manager.h"
#include "SDL.h"
#include "terrain_blending.h"
#include "memguard.h"
#include "GameStateManager.h"
#include "frame_time.h"
#include "wurm_game.h"
#include "game_state.h"
#include "combat_menu.h"
#include "chunk.h"
#include "hero_creation.h"
#include "gold_system.h"
#include "starting_menu.h"
#include "game_loop.h"
#include "music.h"
#include "day_night.h"
#include "boss.h"
#include "monster.h"
#include "StartMenuState.h"
#include "MainGameState.h"
#include "GameSession.h"
#include "stairs.h"
#include "OpenGL_context.h"
#include "projectile.h"
#include "steam_wrapper.h"
#include <time.h>

// for HACK Disable DPI scaling
#ifdef _WIN32
#include <windows.h>
#endif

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

const char *watermark = "🎮 Optolith – Built by ArChanum with assistance of 📎 Copilot & 🤖 Grok – 2025 & 2026";

typedef enum {
    STATE_MENU,
    STATE_SETUP,
    STATE_GAME,
    STATE_CLEANUP,
    STATE_EXIT
} AppState;

static AppState app_state = STATE_MENU;
static GameStateManager manager = { .top = -1 };    // TODO put this into a new "Engine" struct? and malloc it?
static Uint32 last_frame_time = 0;

//BEGIN main_game

//main_game stuff
static StartMenuResult result;
static GameState* game = NULL;
static Kaempfer* previous_hero = NULL;
static Item saved_backpack[MAX_BACKPACK_ITEMS];
static int saved_backpack_count = 0;
static RuestungsElement saved_armour[MAX_RUESTUNGEN];
static RuestungsElement* saved_armour_ptrs[MAX_RUESTUNGEN];
static int saved_armour_count = 0;
static bool menu_state_pushed = false;

// STATE_MENU — Start menu logic
static void handle_state_menu(void) {

    // First time entering the menu: push the menu state
    if (!menu_state_pushed) {

        GameStateInterface* menu_state =
        create_start_menu_state(default_font,
                                starter_background_gl,
                                starter_cursor_sprite);

        menu_state->pause_when_covered = false;

        push_state(&manager, menu_state);
        init_game_loop(&manager);

        menu_state_pushed = true;
    }

    // Run the menu state
    tick_game_loop(&manager);

    // Menu finished → pop happened → manager.top < 0
    if (manager.top < 0) {

        menu_state_pushed = false;
        result = get_start_menu_result(NULL);

        // Player chose QUIT
        if (result == STARTER_QUIT) {
            app_state = STATE_EXIT;
            return;
        }

        // Player chose CONTINUE → validate preserved hero
        if (result == STARTER_CONTINUE) {

            if (!g_session.preserved_hero ||
                !g_session.preserved_hero->name ||
                strlen(g_session.preserved_hero->name) == 0)
            {
                printf("⚠️ No preserved hero found. Falling back to NEW GAME.\n");
                result = STARTER_NEW_GAME;
            }
            else
            {
                // Save preserved hero + inventory + armor
                previous_hero = g_session.preserved_hero;

                memcpy(saved_backpack,
                       g_session.preserved_backpack,
                       sizeof(Item) * g_session.preserved_backpack_count);

                saved_backpack_count = g_session.preserved_backpack_count;

                saved_armour_count = previous_hero->ruestungAnzahl;

                memcpy(saved_armour,
                       previous_hero->ruestung,
                       sizeof(RuestungsElement) * saved_armour_count);

                memcpy(saved_armour_ptrs,
                       previous_hero->ruestung_ptr,
                       sizeof(RuestungsElement*) * saved_armour_count);

                // Clear preserved session
                g_session.preserved_hero = NULL;
                g_session.preserved_backpack_count = 0;
            }
        }

        // Fade out menu music + unload world chunks
        Mix_FadeOutMusic(1000);
        deactivate_music_system();
        unload_all_chunks();

        // Move to game setup
        app_state = STATE_SETUP;
    }
}

// STATE_SETUP — Create world, hero, systems, and push main game
static void handle_state_setup(void) {

    // Initialize systems required before creating the game
    init_projectile_system();
    init_monster_definitions();
    day_night_init();
    init_gold_resources();

    // Allocate GameState
    game = game_state_create();
    if (!game) {
        printf("ERROR: failed to allocate GameState\n");
        app_state = STATE_EXIT;
        return;
    }

    game->return_to_menu = false;
    game->game_over_state_pushed = false;

    // NEW GAME
    if (result == STARTER_NEW_GAME) {

        worldSeed = rand();
        init_world_rng(worldSeed);

        game->player = create_custom_hero();
    }

    // CONTINUE GAME
    else if (result == STARTER_CONTINUE && previous_hero) {

        game->player = previous_hero;

        memcpy(game->backpack,
               saved_backpack,
               sizeof(Item) * saved_backpack_count);

        game->backpack_count = saved_backpack_count;

        // Deep-copy armor pointers
        for (int i = 0; i < saved_armour_count; i++) {

            game->player->ruestung[i] = saved_armour[i];

            RuestungsElement* armor_copy = malloc(sizeof(RuestungsElement));
            if (armor_copy) {
                memcpy(armor_copy,
                       saved_armour_ptrs[i],
                       sizeof(RuestungsElement));
                game->player->ruestung_ptr[i] = armor_copy;
            } else {
                game->player->ruestung_ptr[i] = NULL;
            }
        }

        game->player->ruestungAnzahl = saved_armour_count;
        previous_hero = NULL;
    }

    // Make GameState globally accessible
    set_game_state(game);

    // Link Kaempfer to player unit
    game->player_unit.kaempfer_ptr = game->player;
    game->player_unit.owns_kaempfer = true;

    // Combat + world initialization
    init_combat_state(game);
    delete_all_enemies(game);

    bool assign_gear = (result == STARTER_NEW_GAME);

    initialisiereHeld(game, 1, 16, assign_gear);    // HACK to fix Kraken spawn & spawn the Hero near the house...
    //initialisiereHeld(game, 16, 16, assign_gear); // NOTE: old, Zelda spawn
    //initialisiereHeld(game, -CHUNK_SIZE + 15, 16, assign_gear); // BUG Kraken wont spawn, when i spawn here? too far away?

    reset_chunk_center();
    init_combat_menu(game);
    initialize_player_unit(game);
    update_chunk_grid(game);

    int base_x = game->player->position.x / TILE_SIZE;
    int base_y = game->player->position.y / TILE_SIZE;

    initialize_vendors(game, base_x, base_y);
    spawn_test_chest(game, 8174, 8173);

    // Spawn interactables
    spawn_game_console(game, -CHUNK_SIZE + 15, 12);
    spawn_chess_table(game, -CHUNK_SIZE + 15, 15);
    spawn_cave_entrance(game, 11, 11);

    // Bosses / minigames
    activate_succubus(game, base_x - 5, base_y - 4);
    activate_shaia(game, base_x - 3, base_y - 2);

    // Music
    initialize_music_system(&game->music);

    // Push main game state
    GameStateInterface* main_game_state =
    create_main_game_state(game, &manager);

    main_game_state->pause_when_covered = false;

    push_state(&manager, main_game_state);
    init_game_loop(&manager);

    // Switch to gameplay
    app_state = STATE_GAME;
}

// STATE_GAME — Run the main game loop
static void handle_state_game(void) {

    tick_game_loop(&manager);

    // Main game popped → game ended
    if (manager.top < 0) {

        GameOutcome outcome = get_last_game_outcome();

        // Clear global game pointer
        set_game_state(NULL);

        deactivate_music_system();

        if (outcome == GAME_RETURN_TO_MENU) {
            app_state = STATE_MENU;
        } else {
            app_state = STATE_EXIT;
        }
    }
}

// STATE_CLEANUP — Final cleanup before exit
static void handle_state_cleanup(void) {
    app_state = STATE_EXIT;
}

static void main_loop(void) {

    frame_time_begin();
    Uint32 now = g_frame_time.ticks;

    // Frame limiting (disabled on Emscripten)
    if (FRAME_DELAY_MS > 0) {
        Uint32 elapsed = now - last_frame_time;
        if (elapsed < FRAME_DELAY_MS) {
            SDL_Delay(FRAME_DELAY_MS - elapsed);
            frame_time_begin();
            now = g_frame_time.ticks;
        }
    }

    last_frame_time = now;

    // Run the current app state
    switch (app_state) {
        case STATE_MENU:    handle_state_menu();    break;
        case STATE_SETUP:   handle_state_setup();   break;
        case STATE_GAME:    handle_state_game();    break;
        case STATE_CLEANUP: handle_state_cleanup(); break;
        case STATE_EXIT:    break;
    }

    #ifdef __EMSCRIPTEN__
    // If the game wants to exit, stop the JS loop and close the window/tab
    if (app_state == STATE_EXIT) {
        notify_quit();              // JS → window.close()
        emscripten_cancel_main_loop();
        return;
    }
    #endif
}

// Centralized cleanup
static void shutdown_resources(void) {

    unload_all_chunks();
    game_shutdown();
    sdl_shutdown(); // also calls renderer_shutdown(), shaders_shutdown(), gl_shutdown()
}

int main(int argc, char *argv[]) {

    (void)argc;
    (void)argv;

    printf("%s\n", watermark);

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

    // NOTE: If exactly 3 arguments: pack assets
    if (argc == 3) {
        printf("📦 Packing assets: %s → %s\n", argv[1], argv[2]);
        pack_assets(argv[1], argv[2]);
    } else {
        printf("ℹ️ No asset pack arguments provided ... skipping pack step.\n");
    }

    if (!sdl_init("Optolith", WINDOW_WIDTH, WINDOW_HEIGHT)) {
        printf("❌ SDL initialization failed.\n");
        sdl_shutdown();
        return 1;
    }

    apply_main_game_config();

    srand((unsigned int)time(NULL));
    worldSeed = rand();
    init_world_rng(worldSeed);
    init_chunk_manager();
    load_blend_templates();

    init_neat_for_wurm();

    printf("🧍 Kaempfer struct size: %zu bytes\n", sizeof(Kaempfer));
    printf("👯‍♀️ Unit struct size: %zu bytes\n", sizeof(Unit));

    game_init();

    #ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(main_loop, 0, 1);
    #else
    while (app_state != STATE_EXIT) {
        main_loop();
    }
    #endif

    shutdown_resources();

    return 0;
}
