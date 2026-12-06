
//  log.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "frame_time.h"
#include "game_state.h"
#include "log.h"

#define CHAR_LIMIT_PER_LINE 64

char message_buffer[MAX_MESSAGES][192];
uint8_t message_head = 0;
int message_scroll = 0;
bool message_scroll_locked = false;
uint32_t last_manual_scroll_time = 0;

static bool autoscroll_active = false;
static uint32_t autoscroll_timer = 0;
static int autoscroll_steps = 0;
static int autoscroll_total_slices = 0;

void log_message(const char* msg) {
    int len = strlen(msg);
    const int max_len = CHAR_LIMIT_PER_LINE;
    bool is_continued = false;
    int slice_count = 0;

    int message_start_index = message_head;

    while (len > 0) {
        char slice[192];

        // Copy at most max_len characters
        int copy_len = len > max_len ? max_len : len;
        memcpy(slice, msg, copy_len);
        slice[copy_len] = '\0';

        // Prefix continuation lines safely
        if (is_continued) {
            char temp[192];
            // Safe bounded copy: leave room for prefix
            snprintf(temp, sizeof(temp), "...%.*s",
                     (int)(sizeof(temp) - 4), slice);
            strncpy(slice, temp, sizeof(slice));
            slice[sizeof(slice) - 1] = '\0';
        }

        // Add "..." suffix if more text remains
        if (len > max_len) {
            size_t slen = strlen(slice);
            if (slen + 3 < sizeof(slice)) {
                slice[slen]     = '.';
                slice[slen + 1] = '.';
                slice[slen + 2] = '.';
                slice[slen + 3] = '\0';
            }
        }

        // Copy slice into message buffer safely
        strncpy(message_buffer[message_head], slice,
                sizeof(message_buffer[message_head]));
        message_buffer[message_head][sizeof(message_buffer[message_head]) - 1] = '\0';

        message_head = (message_head + 1) % MAX_MESSAGES;
        slice_count++;

        msg += copy_len;
        len -= copy_len;
        is_continued = true;
    }

    // Optional blank line after multi-line messages
    if (slice_count > 1) {
        strncpy(message_buffer[message_head], " ",
                sizeof(message_buffer[message_head]));
        message_buffer[message_head][sizeof(message_buffer[message_head]) - 1] = '\0';

        message_head = (message_head + 1) % MAX_MESSAGES;
        slice_count++;
    }

    message_scroll = message_start_index;
    autoscroll_active = true;
    autoscroll_timer = 0;
    autoscroll_steps = 0;
    autoscroll_total_slices = slice_count;
    message_scroll_locked = false;
}

void tick_log_system(uint32_t delta_time) {
    if (message_scroll_locked) {

        Uint32 now = g_frame_time.ticks;

        if (now - last_manual_scroll_time >= 4000) {
            message_scroll_locked = false;
        } else {
            return;
        }
    }

    if (!autoscroll_active) return;

    autoscroll_timer += delta_time;

    if (autoscroll_timer >= 2000) {
        autoscroll_timer = 0;
        message_scroll = (message_scroll + 1) % MAX_MESSAGES;
        autoscroll_steps++;

        if (autoscroll_steps >= autoscroll_total_slices) {
            autoscroll_active = false;
            message_scroll_locked = true;
        }
    }
}

void tick_notification_timer(GameState* state, uint32_t delta_time) {
    if (state->notifTimer > 0) {
        if (state->notifTimer < delta_time)
            state->notifTimer = 0;
        else
            state->notifTimer -= delta_time;
    }
}
