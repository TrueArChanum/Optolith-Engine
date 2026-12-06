
//  log.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "game_state.h"
#include <stdbool.h>
#include <stdint.h>

enum {  MAX_MESSAGES         = 64,
        MAX_WOUNDS_PER_PAGE  =  7 };

extern char message_buffer[MAX_MESSAGES][192];
extern uint8_t message_head;
extern int message_scroll;

extern bool message_scroll_locked;
extern uint32_t last_manual_scroll_time;

void log_message(const char* msg);
void tick_log_system(uint32_t delta_time);
void tick_notification_timer(GameState* state, uint32_t delta_time);
