
/*
// TODO
Impact sound .wav
Boulder.png better colours
Death Animations & Sound/Bone Scatter: On death, spawn random pixel “bones” flying outward.
*/

//  boulder.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "boulder.h"
#include "frame_time.h"
#include "game_init.h"
#include "game_state.h"
#include "input.h"  // is_tile_blocked()
#include "rules.h"
#include "push.h"
#include "movement.h"
#include "effects.h"

enum { BOULDER_WEIGHT = 2 }; // minimum Power required to push (e.g., 2)

void boulder_try_hit_target(Boulder* b, GameState* state) {
    int tx = b->movement.logical_x;
    int ty = b->movement.logical_y;

    Kaempfer* target = get_actor_at_tile(state, tx, ty);
    if (!target || !target->active || target->istTot) return;

    bool hit = false;

    int iter = (b->pusherKraft > 8) ? 8 : b->pusherKraft;
    for (int i = 0; i < iter; ++i) {
        Kaempfer dummy = {0};
        dummy.name = "Boulder";
        dummy.Kraft = b->pusherKraft;          // scale attacks off pusher power
        dummy.schadentyp = ST_TRAUMA;
        dummy.Waffenfertigkeit = 1;
        dummy.waehlteWaffe.diceType = 10;
        dummy.waehlteWaffe.bonusSchaden = b->pusherKraft;  // flat power bonus

        rng_seed(&dummy.rng, rng_next(&b->rng));
        uint8_t trefferwurf = (uint8_t)(rng_range(&b->rng, 20) + 1);

        AttackResult result = fuehreAngriffMitErgebnis(&dummy, target, false, TZ_BRUST,
                                                       trefferwurf,
                                                       dummy.schadentyp,
                                                       dummy.waehlteWaffe.diceType,
                                                       dummy.waehlteWaffe.bonusSchaden);

        printf("[Boulder Impact %d] %s\n", i + 1, result.statusText);

        if (!result.getroffen) {
            push_flash(target->position.x, target->position.y, "miss!", 10);
            continue;
        }

        hit = true;
    }

    if (hit) {
        bool died = checkBesiegt(target, false);
        play_sound_near_player(state, target->position.x, target->position.y, "hit");

        if (died && target == state->player && state->player->istTot && !state->game_over) {
            state->game_over = true;
        }
    } else {
        play_sound_near_player(state, target->position.x, target->position.y, "miss");
    }

    // 🆕 Always stop rolling after impact unless update_boulders decides to push further
    b->is_rolling = false;
    b->render_unit.anim_state = STATE_FROZEN;
    b->render_unit.direction = b->direction;
    if (b->render_unit.kaempfer_ptr) {
        b->render_unit.kaempfer_ptr->isDashing = false;
        b->render_unit.kaempfer_ptr->dash_active_until = 0;
    }
}

void init_boulder(Boulder* b, int tile_x, int tile_y, Direction dir, Kaempfer* pusher, int damage) {
    b->position.x = tile_x * TILE_SIZE;
    b->position.y = tile_y * TILE_SIZE;
    b->direction  = dir;
    b->active     = true;
    b->is_rolling = false;
    b->sprite_sheet = boulder_sheet;

    b->pusherKraft = pusher ? pusher->Kraft : 2;  // snapshot default; will be overwritten at push time
    b->Kraft = BOULDER_WEIGHT;                    // the boulder's weight threshold (was 0, causing toddlers to push)

    b->roll_range = 1;                            // fix value

    b->damage = damage;

    movement_init(&b->movement, tile_x, tile_y, NULL, NULL);
    b->movement.logical_x = tile_x;
    b->movement.logical_y = tile_y;
    b->movement.render_x  = tile_x * TILE_SIZE;
    b->movement.render_y  = tile_y * TILE_SIZE;
    b->movement.target_x  = b->movement.render_x;
    b->movement.target_y  = b->movement.render_y;
    b->movement.state     = MOVE_IDLE;

    b->render_unit.sprite_sheet   = boulder_sheet;
    b->render_unit.anim_state     = STATE_FROZEN;
    b->render_unit.direction      = dir;
    b->render_unit.movement       = &b->movement;
    b->render_unit.current_frame  = 0;
    b->render_unit.last_frame_time= 0;
    b->render_unit.frameToDraw    = 0;
    b->render_unit.frameDuration  = 0;
    b->render_unit.anim_offset    = rng_next(&world_rng) % 1000;

    static Kaempfer dummy_boulder_actor = {
        .name = "Boulder",
        .Kraft = 255,
        .schadentyp = ST_TRAUMA,
        .active = true,
        .istTot = false,
        .isDashing = false,
        .dash_active_until = 0,
    };
    b->render_unit.kaempfer_ptr = &dummy_boulder_actor;

    b->movement.owner = &b->render_unit;

    uint32_t seed = worldSeed ^ ((((uint32_t)tile_x & 0xFFFFu) << 8) | ((uint32_t)tile_y & 0xFFu));
    rng_seed(&b->rng, seed);
}

void update_boulders(GameState* state) {
    for (int i = 0; i < MAX_BOULDERS; ++i) {
        Boulder* b = &state->boulders[i];
        if (!b->active || !b->is_rolling) continue;

        if (b->movement.render_x == b->movement.target_x &&
            b->movement.render_y == b->movement.target_y) {

            b->roll_range--;

        int next_x = b->movement.logical_x + direction_dx(b->direction);
        int next_y = b->movement.logical_y + direction_dy(b->direction);

        Kaempfer* collision_target = get_actor_at_tile(state, next_x, next_y);

        MovementMode mode = MOVE_MODE_DEFAULT;
        bool blocked = is_tile_blocked(next_x, next_y, state, mode);

        if (b->roll_range <= 0 || collision_target || blocked) {

            if (collision_target) {
                    // Update Boulder position and sync visuals
                    b->movement.logical_x = next_x;
                    b->movement.logical_y = next_y;
                    b->movement.render_x = next_x * TILE_SIZE;
                    b->movement.render_y = next_y * TILE_SIZE;

                    boulder_try_hit_target(b, state);

                    Unit* target_unit = find_unit_for_actor(state, collision_target);
                    if (target_unit) {
                        bool pushed = try_push_unit(state, &b->render_unit, target_unit, b->direction);

                        int follow_x = next_x + direction_dx(b->direction);
                        int follow_y = next_y + direction_dy(b->direction);

                        if (pushed && b->roll_range > 0 &&
                            !is_tile_blocked(follow_x, follow_y, state, mode) &&
                            !get_actor_at_tile(state, follow_x, follow_y)) {
                            movement_force_start_with_speed(&b->movement, b->direction, 8);  // harsh push

                            b->render_unit.anim_state = STATE_MOVING;
                        b->render_unit.direction = b->direction;
                        continue;
                            }
                    }

                    // 🆕 If we collided but didn’t push further, stop and clear dash
                    b->is_rolling = false;
                    b->render_unit.anim_state = STATE_FROZEN;
                    b->render_unit.direction = b->direction;
                    if (b->render_unit.kaempfer_ptr) {
                        b->render_unit.kaempfer_ptr->isDashing = false;
                        b->render_unit.kaempfer_ptr->dash_active_until = 0;
                    }
                    continue;
                }

                // When Boulder stops without collision
                b->is_rolling = false;
                b->render_unit.anim_state = STATE_FROZEN;
                b->render_unit.direction = b->direction;
                if (b->render_unit.kaempfer_ptr) {
                    b->render_unit.kaempfer_ptr->isDashing = false;
                    b->render_unit.kaempfer_ptr->dash_active_until = 0;
                }
                continue;
            }

            // Keep rolling forward
            movement_start(&b->movement, b->direction);
            b->render_unit.anim_state = STATE_MOVING;
            b->render_unit.direction = b->direction;

            // Mark Boulder as "dashing" for visuals
            if (b->render_unit.kaempfer_ptr) {
                b->render_unit.kaempfer_ptr->isDashing = true;
                b->render_unit.kaempfer_ptr->dash_active_until = g_frame_time.ticks + 100;

            }
        }
    }
}

Boulder* get_boulder_from_unit(GameState* state, Unit* u) {
    for (int i = 0; i < state->boulder_count; ++i) {
        if (&state->boulders[i].render_unit == u) {
            return &state->boulders[i];
        }
    }
    return NULL;
}
