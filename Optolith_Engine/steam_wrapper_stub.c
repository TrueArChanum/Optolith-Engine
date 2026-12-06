
// steam_wrapper_stub.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/*
 *    NOTE: steam_wrapper_stub.c
 *
 *    This file provides a complete NO‑STEAM fallback implementation of the
 *    steam_wrapper API. It contains pure C stubs for all functions so the
 *    game can be compiled with a plain C compiler (gcc) without requiring:
 *
 *        - Steamworks SDK headers
 *        - C++ compiler
 *        - Linking against steam_api(s)
 *
 *    The real Steam implementation lives in steam_wrapper_real.cpp and is
 *    only compiled when building the Steam-enabled version of the game
 *    using g++.
 *
 */

#include "steam_wrapper.h"

bool steam_init(void) { return false; }
void steam_update(void) {}
void steam_shutdown(void) {}

void steam_request_current_stats(void) {}
void steam_unlock_achievement(const char *id) { (void)id; }
void steam_set_int_stat(const char *name, int value) { (void)name; (void)value; }
void steam_store_stats(void) {}

void steam_set_stats_ready_callback(steam_stats_ready_cb cb) { (void)cb; }
void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb) { (void)cb; }

void steam_find_leaderboard(const char *name) { (void)name; }
void steam_upload_score(int score) { (void)score; }
void steam_download_score(void) {}
void steam_download_top3(void) {}

void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb) { (void)cb; }
void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb) { (void)cb; }
void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb) { (void)cb; }
void steam_set_leaderboard_top_callback(steam_leaderboard_top_cb cb) { (void)cb; }

bool steam_is_initialized(void) { return false; }
uint64_t steam_get_own_steamid(void) { return 0; }

void steam_disable_leaderboards(void) {}
