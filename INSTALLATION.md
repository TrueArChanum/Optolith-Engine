
# ⛧ Optolith-Engine * Installation Guide

### A) Download the full source-code: ### 

[Optolith-Engine/Optolith_Engine](https://github.com/TrueArChanum/Optolith-Engine/tree/main/Optolith_Engine)


### B) Download the Assets.pak: ###

**[🦠 ☢️ Download the latest release](https://github.com/TrueArChanum/Optolith-Engine/releases/latest)**

Unzip/extract the Assets.pak and put it into the ROOT-Folder of the Optolith_Engine!

### C) Install dependencies, if u wanna build it: ###

> //NOTE: e.g. on Arch Linux (btw.):

```bash
sudo pacman -S sdl2 sdl2_mixer sdl2_ttf sdl2_image
```

---

Check out the [main.c](https://github.com/TrueArChanum/Optolith-Engine/tree/main/Optolith_Engine/main.c) for additional options to build the engine.

Open a Terminal in the Root folder and run one of these gcc-commands (...idk how to build it on Windows xD ).

---

## 🐧 Linux Build

```bash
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
```

---

## 🪟 Windows 11 Build

```bash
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
```

---

Open a Terminal in the ROOT-folder an run:

---

## 🐧 RUN on Linux

> //NOTE: do not forget to make the "run.sh" executable!

```bash
./run.sh
```

or

```bash
./Optolith
```

> // ...if u were able to fix Linux-ABI-Hell...

---

## 🪟 Run on Windows 11

./Optolith.exe

> //NOTE: when u use [WINE](https://github.com/wine-mirror), the "Optolith.exe" will work fine on e.g. Arch Linux too!

---

⛧ Best regards,

ArChanum
