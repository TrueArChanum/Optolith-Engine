
//  shaia_tile_renderer.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once
#include "shaia_tile_types.h"
#include "OpenGL_sprite_batch.h"
#include <stdint.h>

void shaia_tiles_init(GLuint tileset_tex, int atlas_cols, int atlas_rows);
void shaia_tiles_set_map(ShaiaTileMap* map);
void shaia_tiles_update(float dt);

void shaia_tiles_render(SpriteBatchGL* batch,
                        float cam_x, float cam_y,
                        float resx, float resy);

void shaia_tiles_init_faces();
