
// steam_wrapper.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef STEAM_WRAPPER_H
#define STEAM_WRAPPER_H

#include <stdbool.h>
#include <stdint.h> // for uint64_t

#define STEAM_LB_TOP_COUNT 3

#ifdef __cplusplus
extern "C" {
    #endif

    typedef void (*steam_stats_ready_cb)(void);
    typedef void (*steam_achievement_stored_cb)(const char *name);

    bool steam_init(void);
    void steam_update(void);
    void steam_shutdown(void);

    void steam_request_current_stats(void);
    void steam_unlock_achievement(const char *id);
    void steam_set_int_stat(const char *name, int value);
    void steam_store_stats(void);

    void steam_set_stats_ready_callback(steam_stats_ready_cb cb);
    void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb);

    // Leaderboard callbacks
    typedef void (*steam_leaderboard_found_cb)(bool success);
    typedef void (*steam_leaderboard_uploaded_cb)(bool success, int new_rank);
    typedef void (*steam_leaderboard_downloaded_cb)(int score, int rank);

    // Top‑N (here: Top‑3) leaderboard callback
    // count: how many entries (0..3)
    // scores[i], ranks[i], steamIDs[i] valid for i in [0, count)
    typedef void (*steam_leaderboard_top_cb)(int count,
                                             const int scores[STEAM_LB_TOP_COUNT],
                                             const int ranks[STEAM_LB_TOP_COUNT],
                                             const uint64_t steamIDs[STEAM_LB_TOP_COUNT]);

    // Leaderboard API
    void steam_find_leaderboard(const char *name);
    void steam_upload_score(int score);
    void steam_download_score(void);   // around user
    void steam_download_top3(void);    // global top 3

    void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb);
    void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb);
    void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb);
    void steam_set_leaderboard_top_callback(steam_leaderboard_top_cb cb);

    bool steam_is_initialized(void);

    // Helper: get local player's SteamID as uint64
    uint64_t steam_get_own_steamid(void);

    // Optional safety switch for leaderboards
    void steam_disable_leaderboards(void);

    #ifdef __cplusplus
}
#endif

#endif



/* BUG with windows?
// steam_wrapper.h

#ifndef STEAM_WRAPPER_H
#define STEAM_WRAPPER_H

#include <stdbool.h>
#include <stdint.h> // for uint64_t

#define STEAM_LB_TOP_COUNT 3

#ifdef __cplusplus
extern "C" {
    #endif

    typedef void (*steam_stats_ready_cb)(void);
    typedef void (*steam_achievement_stored_cb)(const char *name);

    bool steam_init(void);
    void steam_update(void);
    void steam_shutdown(void);

    void steam_request_current_stats(void);
    void steam_unlock_achievement(const char *id);
    void steam_set_int_stat(const char *name, int value);
    void steam_store_stats(void);

    void steam_set_stats_ready_callback(steam_stats_ready_cb cb);
    void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb);

    // Leaderboard callbacks
    typedef void (*steam_leaderboard_found_cb)(bool success);
    typedef void (*steam_leaderboard_uploaded_cb)(bool success, int new_rank);
    typedef void (*steam_leaderboard_downloaded_cb)(int score, int rank);

    // Top‑N (here: Top‑3) leaderboard callback
    // count: how many entries (0..3)
    // scores[i], ranks[i], steamIDs[i] valid for i in [0, count)
    typedef void (*steam_leaderboard_top_cb)(int count,
                                             const int scores[STEAM_LB_TOP_COUNT],
                                             const int ranks[STEAM_LB_TOP_COUNT],
                                             const uint64_t steamIDs[STEAM_LB_TOP_COUNT]);

    // Leaderboard API
    void steam_find_leaderboard(const char *name);
    void steam_upload_score(int score);
    void steam_download_score(void);   // around user
    void steam_download_top3(void);    // global top 3

    void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb);
    void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb);
    void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb);
    void steam_set_leaderboard_top_callback(steam_leaderboard_top_cb cb);

    bool steam_is_initialized(void);

    // Helper: get local player's SteamID as uint64
    uint64_t steam_get_own_steamid(void);

    #ifdef __cplusplus
}
#endif

#endif
*/


/* old
#ifndef STEAM_WRAPPER_H
#define STEAM_WRAPPER_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
    #endif

    typedef void (*steam_stats_ready_cb)(void);
    typedef void (*steam_achievement_stored_cb)(const char *name);

    bool steam_init(void);
    void steam_update(void);
    void steam_shutdown(void);

    void steam_request_current_stats(void);
    void steam_unlock_achievement(const char *id);
    void steam_set_int_stat(const char *name, int value);
    void steam_store_stats(void);

    void steam_set_stats_ready_callback(steam_stats_ready_cb cb);
    void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb);

    // Leaderboard callbacks
    typedef void (*steam_leaderboard_found_cb)(bool success);
    typedef void (*steam_leaderboard_uploaded_cb)(bool success, int new_rank);
    typedef void (*steam_leaderboard_downloaded_cb)(int score, int rank);

    // Leaderboard API
    void steam_find_leaderboard(const char *name);
    void steam_upload_score(int score);
    void steam_download_score(void);

    void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb);
    void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb);
    void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb);

    bool steam_is_initialized(void);

    #ifdef __cplusplus
}
#endif

#endif

*/
