
// steam_wrapper.cpp

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

/* NOTE: not needed anymore...
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
*/

#include "steam_wrapper.h"
//#include "./sdk/public/steam/steam_api.h"
//#include "./sdk/public/steam/steam_api_flat.h"

#include "steam/steam_api.h"
#include "steam/steam_api_flat.h"

#include "wurm_achievements.h" // for ach_mark_unlocked()
#include <stdio.h>
#include <stdint.h>

static bool g_steam_ok = false;
static bool g_lb_safe  = true;   // safety flag for leaderboards

static steam_stats_ready_cb        g_stats_ready_cb        = nullptr;
static steam_achievement_stored_cb g_achievement_stored_cb = nullptr;

// Steam Callback Classes

class StatsReceivedCallback {
public:
    STEAM_CALLBACK(StatsReceivedCallback, OnStatsReceived, UserStatsReceived_t);
} g_stats_received;

void StatsReceivedCallback::OnStatsReceived(UserStatsReceived_t *p) {
    (void)p;
    if (g_stats_ready_cb)
        g_stats_ready_cb();
}

class AchievementStoredCallback {
public:
    STEAM_CALLBACK(AchievementStoredCallback, OnAchievementStored, UserAchievementStored_t);
} g_achievement_stored;

void AchievementStoredCallback::OnAchievementStored(UserAchievementStored_t *p) {
    if (g_achievement_stored_cb && p)
        g_achievement_stored_cb(p->m_rgchAchievementName);
}

// Small helper for leaderboard readiness
static bool lb_ready() {
    return g_steam_ok && g_lb_safe && SteamUserStats();
}

// C API Implementation

// NOTE: Flat API did work!
// NOTE: maybe rollback and try this Solution: Using MSVC instead of MinGW might resolve the problem.
/*
extern "C" bool steam_init(void) {
    g_steam_ok = SteamAPI_Init();
    if (!g_steam_ok) {
        printf("Steam: SteamAPI_Init failed\n");
        return false;
    }

    printf("Steam: Initialized\n");


    // 🔍 win diagnostic block:
    #ifdef _WIN32
    {
        HMODULE h = GetModuleHandleA("steam_api64.dll");
        if (h) {
            char path[MAX_PATH] = {0};
            GetModuleFileNameA(h, path, MAX_PATH);
            printf("Loaded steam_api64.dll from: %s\n", path);
        } else {
            printf("steam_api64.dll not loaded yet\n");
        }

        printf("Expected ISteamUser version: %s\n", STEAMUSER_INTERFACE_VERSION);
        printf("Expected ISteamUserStats version: %s\n", STEAMUSERSTATS_INTERFACE_VERSION);
    }
    #endif


    steam_request_current_stats();
    return true;
}
*/

extern "C" bool steam_init(void) {
    g_steam_ok = SteamAPI_Init();
    if (!g_steam_ok) {
        printf("Steam: SteamAPI_Init failed\n");
        return false;
    }

    printf("Steam: Initialized\n");
    steam_request_current_stats();
    return true;
}


extern "C" void steam_update(void) {
    if (g_steam_ok)
        SteamAPI_RunCallbacks();
}

extern "C" void steam_shutdown(void) {
    if (g_steam_ok) {
        SteamAPI_Shutdown();
        g_steam_ok = false;
    }
    printf("Steam: Shutdown\n");
}

//  NOTE use flat API
extern "C" void steam_request_current_stats(void) {
    if (g_steam_ok && SteamUserStats() && SteamUser()) {

        uint64_t id64 = SteamAPI_ISteamUser_GetSteamID(SteamUser());
        uint64 steamID = (uint64)id64;   // HACK to make Windows not crash

        CSteamID id(steamID);

        SteamUserStats()->RequestUserStats(id);
    }
}

/*
// NOTE: OLD, WARNING BUG Windows & GetSteamID
extern "C" void steam_request_current_stats(void) {
    if (g_steam_ok && SteamUserStats() && SteamUser()) {
        CSteamID id = SteamUser()->GetSteamID();    // ?
        SteamUserStats()->RequestUserStats(id);
    }
}
*/

extern "C" void steam_unlock_achievement(const char *id) {
    if (!id)
        return;

    if (!ach_mark_unlocked(id))
        return; // prevent spam

    printf("[ACHIEVEMENT] Triggered: %s\n", id);

    if (g_steam_ok && SteamUserStats()) {
        SteamUserStats()->SetAchievement(id);
        SteamUserStats()->StoreStats();
    }
}

extern "C" void steam_set_int_stat(const char *name, int value) {
    if (!name) return;
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->SetStat(name, value);
}

extern "C" void steam_store_stats(void) {
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->StoreStats();
}

extern "C" void steam_set_stats_ready_callback(steam_stats_ready_cb cb) {
    g_stats_ready_cb = cb;
}

extern "C" void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb) {
    g_achievement_stored_cb = cb;
}

// Leaderboard Support

static SteamLeaderboard_t g_leaderboard = 0;

static steam_leaderboard_found_cb      g_lb_found_cb      = nullptr;
static steam_leaderboard_uploaded_cb   g_lb_uploaded_cb   = nullptr;
static steam_leaderboard_downloaded_cb g_lb_downloaded_cb = nullptr;
static steam_leaderboard_top_cb        g_lb_top_cb        = nullptr;

class LeaderboardFindResult {
public:
    CCallResult<LeaderboardFindResult, LeaderboardFindResult_t> m_call;

    void OnFindLeaderboard(LeaderboardFindResult_t *p, bool bIOFailure) {
        if (bIOFailure || !p || !p->m_bLeaderboardFound) {
            g_leaderboard = 0;
            if (g_lb_found_cb) g_lb_found_cb(false);
            return;
        }

        g_leaderboard = p->m_hSteamLeaderboard;
        if (g_lb_found_cb) g_lb_found_cb(true);
    }
} g_lb_find;

class LeaderboardUploadResult {
public:
    CCallResult<LeaderboardUploadResult, LeaderboardScoreUploaded_t> m_call;

    void OnUploadScore(LeaderboardScoreUploaded_t *p, bool bIOFailure) {
        if (bIOFailure || !p || !p->m_bSuccess) {
            if (g_lb_uploaded_cb) g_lb_uploaded_cb(false, -1);
            return;
        }

        if (g_lb_uploaded_cb)
            g_lb_uploaded_cb(true, p->m_nGlobalRankNew);
    }
} g_lb_upload;

class LeaderboardDownloadResult {
public:
    CCallResult<LeaderboardDownloadResult, LeaderboardScoresDownloaded_t> m_call;

    void OnDownloadScore(LeaderboardScoresDownloaded_t *p, bool bIOFailure) {
        if (bIOFailure || !p || p->m_cEntryCount <= 0) {
            if (g_lb_downloaded_cb) g_lb_downloaded_cb(-1, -1);
            return;
        }

        LeaderboardEntry_t entry;
        if (!SteamUserStats())
            return;

        if (!SteamUserStats()->GetDownloadedLeaderboardEntry(
                p->m_hSteamLeaderboardEntries, 0, &entry, nullptr, 0)) {
            if (g_lb_downloaded_cb) g_lb_downloaded_cb(-1, -1);
            return;
        }

        if (g_lb_downloaded_cb)
            g_lb_downloaded_cb(entry.m_nScore, entry.m_nGlobalRank);
    }
} g_lb_download;

// Top‑3 download support

class LeaderboardDownloadTopResult {
public:
    CCallResult<LeaderboardDownloadTopResult, LeaderboardScoresDownloaded_t> m_call;

    void OnDownloadTop(LeaderboardScoresDownloaded_t *p, bool bIOFailure) {
        if (bIOFailure || !p || p->m_cEntryCount <= 0) {
            if (g_lb_top_cb) {
                int      dummyScores[STEAM_LB_TOP_COUNT]   = {0};
                int      dummyRanks[STEAM_LB_TOP_COUNT]    = {0};
                uint64_t dummyIDs[STEAM_LB_TOP_COUNT]      = {0};
                g_lb_top_cb(0, dummyScores, dummyRanks, dummyIDs);
            }
            return;
        }

        if (!SteamUserStats())
            return;

        int count = p->m_cEntryCount;
        if (count > STEAM_LB_TOP_COUNT) count = STEAM_LB_TOP_COUNT;

        int      scores[STEAM_LB_TOP_COUNT]   = {0};
        int      ranks[STEAM_LB_TOP_COUNT]    = {0};
        uint64_t steamIDs[STEAM_LB_TOP_COUNT] = {0};

        for (int i = 0; i < count; i++) {
            LeaderboardEntry_t entry;
            if (!SteamUserStats()->GetDownloadedLeaderboardEntry(
                    p->m_hSteamLeaderboardEntries, i, &entry, nullptr, 0)) {
                continue;
            }

            scores[i]   = entry.m_nScore;
            ranks[i]    = entry.m_nGlobalRank;
            steamIDs[i] = entry.m_steamIDUser.ConvertToUint64();
        }

        if (g_lb_top_cb) {
            g_lb_top_cb(count, scores, ranks, steamIDs);
        }
    }
} g_lb_download_top;

// C API

extern "C" void steam_find_leaderboard(const char *name) {
    if (!name) return;
    if (!lb_ready()) return;

    SteamAPICall_t call = SteamUserStats()->FindLeaderboard(name);
    g_lb_find.m_call.Set(call, &g_lb_find, &LeaderboardFindResult::OnFindLeaderboard);
}

extern "C" void steam_upload_score(int score) {
    if (!lb_ready() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(
        g_leaderboard,
        k_ELeaderboardUploadScoreMethodKeepBest,
        score,
        nullptr,
        0
    );

    g_lb_upload.m_call.Set(call, &g_lb_upload, &LeaderboardUploadResult::OnUploadScore);
}

extern "C" void steam_download_score(void) {
    if (!lb_ready() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
        g_leaderboard,
        k_ELeaderboardDataRequestGlobalAroundUser,
        -1, 1
    );

    g_lb_download.m_call.Set(call, &g_lb_download, &LeaderboardDownloadResult::OnDownloadScore);
}

extern "C" void steam_download_top3(void) {
    if (!lb_ready() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
        g_leaderboard,
        k_ELeaderboardDataRequestGlobal,
        0, STEAM_LB_TOP_COUNT - 1 // Top 3 entries: indices 0,1,2
    );

    g_lb_download_top.m_call.Set(call, &g_lb_download_top, &LeaderboardDownloadTopResult::OnDownloadTop);
}

// Callback setters

extern "C" void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb) {
    g_lb_found_cb = cb;
}

extern "C" void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb) {
    g_lb_uploaded_cb = cb;
}

extern "C" void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb) {
    g_lb_downloaded_cb = cb;
}

extern "C" void steam_set_leaderboard_top_callback(steam_leaderboard_top_cb cb) {
    g_lb_top_cb = cb;
}

extern "C" bool steam_is_initialized(void) {
    return g_steam_ok;
}

// NOTE Flat API
extern "C" uint64_t steam_get_own_steamid(void) {
    if (!g_steam_ok || !SteamUser())
        return 0;

    return SteamAPI_ISteamUser_GetSteamID(SteamUser());
}

/*
// // WARNING BUG windows!
extern "C" uint64_t steam_get_own_steamid(void) {
    if (!g_steam_ok || !SteamUser()) return 0;
    CSteamID id = SteamUser()->GetSteamID();
    return id.ConvertToUint64();
}
*/

extern "C" void steam_disable_leaderboards(void) {
    g_lb_safe = false;
}







/* BUG with windows?
// steam_wrapper.cpp

#include "steam_wrapper.h"
#include "./sdk/public/steam/steam_api.h"
#include "wurm_achievements.h" // for ach_mark_unlocked()
#include <stdio.h>
#include <stdint.h>

static bool g_steam_ok = false;

static steam_stats_ready_cb g_stats_ready_cb = nullptr;
static steam_achievement_stored_cb g_achievement_stored_cb = nullptr;

// Steam Callback Classes

class StatsReceivedCallback {
public:
    STEAM_CALLBACK(StatsReceivedCallback, OnStatsReceived, UserStatsReceived_t);
} g_stats_received;

void StatsReceivedCallback::OnStatsReceived(UserStatsReceived_t *p) {
    if (g_stats_ready_cb)
        g_stats_ready_cb();
}

class AchievementStoredCallback {
public:
    STEAM_CALLBACK(AchievementStoredCallback, OnAchievementStored, UserAchievementStored_t);
} g_achievement_stored;

void AchievementStoredCallback::OnAchievementStored(UserAchievementStored_t *p) {
    if (g_achievement_stored_cb)
        g_achievement_stored_cb(p->m_rgchAchievementName);
}


// C API Implementation

extern "C" bool steam_init(void) {
    g_steam_ok = SteamAPI_Init();
    if (!g_steam_ok) {
        printf("Steam: SteamAPI_Init failed\n");
        return false;
    }

    printf("Steam: Initialized\n");
    steam_request_current_stats();
    return true;
}

extern "C" void steam_update(void) {
    if (g_steam_ok)
        SteamAPI_RunCallbacks();
}

extern "C" void steam_shutdown(void) {
    if (g_steam_ok) {
        SteamAPI_Shutdown();
        g_steam_ok = false;
    }
    printf("Steam: Shutdown\n");
}

extern "C" void steam_request_current_stats(void) {
    if (g_steam_ok && SteamUserStats() && SteamUser()) {
        CSteamID id = SteamUser()->GetSteamID();
        SteamUserStats()->RequestUserStats(id);
    }
}

extern "C" void steam_unlock_achievement(const char *id) {

    if (!ach_mark_unlocked(id))
        return; // ⭐ prevent spam

    printf("[ACHIEVEMENT] Triggered: %s\n", id);  // ⭐ DEBUG PRINT

    if (g_steam_ok && SteamUserStats()) {
        SteamUserStats()->SetAchievement(id);
        SteamUserStats()->StoreStats();
    }
}

extern "C" void steam_set_int_stat(const char *name, int value) {
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->SetStat(name, value);
}

extern "C" void steam_store_stats(void) {
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->StoreStats();
}

extern "C" void steam_set_stats_ready_callback(steam_stats_ready_cb cb) {
    g_stats_ready_cb = cb;
}

extern "C" void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb) {
    g_achievement_stored_cb = cb;
}


// Leaderboard Support

static SteamLeaderboard_t g_leaderboard = 0;

static steam_leaderboard_found_cb      g_lb_found_cb      = nullptr;
static steam_leaderboard_uploaded_cb   g_lb_uploaded_cb   = nullptr;
static steam_leaderboard_downloaded_cb g_lb_downloaded_cb = nullptr;
static steam_leaderboard_top_cb        g_lb_top_cb        = nullptr;

class LeaderboardFindResult {
public:
    CCallResult<LeaderboardFindResult, LeaderboardFindResult_t> m_call;

    void OnFindLeaderboard(LeaderboardFindResult_t *p, bool bIOFailure) {
        if (bIOFailure || !p->m_bLeaderboardFound) {
            g_leaderboard = 0;
            if (g_lb_found_cb) g_lb_found_cb(false);
            return;
        }

        g_leaderboard = p->m_hSteamLeaderboard;
        if (g_lb_found_cb) g_lb_found_cb(true);
    }
} g_lb_find;

class LeaderboardUploadResult {
public:
    CCallResult<LeaderboardUploadResult, LeaderboardScoreUploaded_t> m_call;

    void OnUploadScore(LeaderboardScoreUploaded_t *p, bool bIOFailure) {
        if (bIOFailure || !p->m_bSuccess) {
            if (g_lb_uploaded_cb) g_lb_uploaded_cb(false, -1);
            return;
        }

        if (g_lb_uploaded_cb)
            g_lb_uploaded_cb(true, p->m_nGlobalRankNew);
    }
} g_lb_upload;

class LeaderboardDownloadResult {
public:
    CCallResult<LeaderboardDownloadResult, LeaderboardScoresDownloaded_t> m_call;

    void OnDownloadScore(LeaderboardScoresDownloaded_t *p, bool bIOFailure) {
        if (bIOFailure || p->m_cEntryCount <= 0) {
            if (g_lb_downloaded_cb) g_lb_downloaded_cb(-1, -1);
            return;
        }

        LeaderboardEntry_t entry;
        SteamUserStats()->GetDownloadedLeaderboardEntry(
            p->m_hSteamLeaderboardEntries, 0, &entry, nullptr, 0);

        if (g_lb_downloaded_cb)
            g_lb_downloaded_cb(entry.m_nScore, entry.m_nGlobalRank);
    }
} g_lb_download;


// Top‑3 download support

class LeaderboardDownloadTopResult {
public:
    CCallResult<LeaderboardDownloadTopResult, LeaderboardScoresDownloaded_t> m_call;

    void OnDownloadTop(LeaderboardScoresDownloaded_t *p, bool bIOFailure) {
        if (bIOFailure || p->m_cEntryCount <= 0) {
            if (g_lb_top_cb) {
                g_lb_top_cb(0, nullptr, nullptr, nullptr);
            }
            return;
        }

        int count = p->m_cEntryCount;
        if (count > STEAM_LB_TOP_COUNT) count = STEAM_LB_TOP_COUNT;

        int      scores[STEAM_LB_TOP_COUNT]   = {0};
        int      ranks[STEAM_LB_TOP_COUNT]    = {0};
        uint64_t steamIDs[STEAM_LB_TOP_COUNT] = {0};

        for (int i = 0; i < count; i++) {
            LeaderboardEntry_t entry;
            SteamUserStats()->GetDownloadedLeaderboardEntry(
                p->m_hSteamLeaderboardEntries, i, &entry, nullptr, 0);

            scores[i]   = entry.m_nScore;
            ranks[i]    = entry.m_nGlobalRank;
            steamIDs[i] = entry.m_steamIDUser.ConvertToUint64();
        }

        if (g_lb_top_cb) {
            g_lb_top_cb(count, scores, ranks, steamIDs);
        }
    }
} g_lb_download_top;


// C API

extern "C" void steam_find_leaderboard(const char *name) {
    if (!g_steam_ok || !SteamUserStats()) return;

    SteamAPICall_t call = SteamUserStats()->FindLeaderboard(name);
    g_lb_find.m_call.Set(call, &g_lb_find, &LeaderboardFindResult::OnFindLeaderboard);
}

extern "C" void steam_upload_score(int score) {
    if (!g_steam_ok || !SteamUserStats() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(
        g_leaderboard,
        k_ELeaderboardUploadScoreMethodKeepBest,
        score,
        nullptr,
        0
    );

    g_lb_upload.m_call.Set(call, &g_lb_upload, &LeaderboardUploadResult::OnUploadScore);
}

extern "C" void steam_download_score(void) {
    if (!g_steam_ok || !SteamUserStats() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
        g_leaderboard,
        k_ELeaderboardDataRequestGlobalAroundUser,
        -1, 1
    );

    g_lb_download.m_call.Set(call, &g_lb_download, &LeaderboardDownloadResult::OnDownloadScore);
}

extern "C" void steam_download_top3(void) {
    if (!g_steam_ok || !SteamUserStats() || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
        g_leaderboard,
        k_ELeaderboardDataRequestGlobal,
        0, STEAM_LB_TOP_COUNT - 1 // Top 3 entries: indices 0,1,2
    );

    g_lb_download_top.m_call.Set(call, &g_lb_download_top, &LeaderboardDownloadTopResult::OnDownloadTop);
}


// Callback setters

extern "C" void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb) {
    g_lb_found_cb = cb;
}

extern "C" void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb) {
    g_lb_uploaded_cb = cb;
}

extern "C" void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb) {
    g_lb_downloaded_cb = cb;
}

extern "C" void steam_set_leaderboard_top_callback(steam_leaderboard_top_cb cb) {
    g_lb_top_cb = cb;
}

extern "C" bool steam_is_initialized(void) {
    return g_steam_ok;
}

extern "C" uint64_t steam_get_own_steamid(void) {
    if (!g_steam_ok || !SteamUser()) return 0;
    CSteamID id = SteamUser()->GetSteamID();
    return id.ConvertToUint64();
}
*/





/* NOTE old
#include "steam_wrapper.h"
#include "./sdk/public/steam/steam_api.h"
#include "wurm_achievements.h" // for ach_mark_unlocked()
#include <stdio.h>

static bool g_steam_ok = false;

static steam_stats_ready_cb g_stats_ready_cb = nullptr;
static steam_achievement_stored_cb g_achievement_stored_cb = nullptr;

// Steam Callback Classes

class StatsReceivedCallback {
public:
    STEAM_CALLBACK(StatsReceivedCallback, OnStatsReceived, UserStatsReceived_t);
} g_stats_received;

void StatsReceivedCallback::OnStatsReceived(UserStatsReceived_t *p) {
    if (g_stats_ready_cb)
        g_stats_ready_cb();
}

class AchievementStoredCallback {
public:
    STEAM_CALLBACK(AchievementStoredCallback, OnAchievementStored, UserAchievementStored_t);
} g_achievement_stored;

void AchievementStoredCallback::OnAchievementStored(UserAchievementStored_t *p) {
    if (g_achievement_stored_cb)
        g_achievement_stored_cb(p->m_rgchAchievementName);
}


// C API Implementation

extern "C" bool steam_init(void) {
    g_steam_ok = SteamAPI_Init();
    if (!g_steam_ok) {
        printf("Steam: SteamAPI_Init failed\n");
        return false;
    }

    printf("Steam: Initialized\n");
    steam_request_current_stats();
    return true;
}

extern "C" void steam_update(void) {
    if (g_steam_ok)
        SteamAPI_RunCallbacks();
}

extern "C" void steam_shutdown(void) {
    if (g_steam_ok) {
        SteamAPI_Shutdown();
        g_steam_ok = false;
    }
    printf("Steam: Shutdown\n");
}

extern "C" void steam_request_current_stats(void) {
    if (g_steam_ok && SteamUserStats()) {
        CSteamID id = SteamUser()->GetSteamID();
        SteamUserStats()->RequestUserStats(id);
    }
}

extern "C" void steam_unlock_achievement(const char *id) {

    if (!ach_mark_unlocked(id))
        return; // ⭐ prevent spam

    printf("[ACHIEVEMENT] Triggered: %s\n", id);  // ⭐ DEBUG PRINT

    if (g_steam_ok && SteamUserStats()) {
        SteamUserStats()->SetAchievement(id);
        SteamUserStats()->StoreStats();
    }
}

extern "C" void steam_set_int_stat(const char *name, int value) {
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->SetStat(name, value);
}

extern "C" void steam_store_stats(void) {
    if (g_steam_ok && SteamUserStats())
        SteamUserStats()->StoreStats();
}

extern "C" void steam_set_stats_ready_callback(steam_stats_ready_cb cb) {
    g_stats_ready_cb = cb;
}

extern "C" void steam_set_achievement_stored_callback(steam_achievement_stored_cb cb) {
    g_achievement_stored_cb = cb;
}

// Leaderboard Support

static SteamLeaderboard_t g_leaderboard = 0;

static steam_leaderboard_found_cb g_lb_found_cb = nullptr;
static steam_leaderboard_uploaded_cb g_lb_uploaded_cb = nullptr;
static steam_leaderboard_downloaded_cb g_lb_downloaded_cb = nullptr;

class LeaderboardFindResult {
public:
    CCallResult<LeaderboardFindResult, LeaderboardFindResult_t> m_call;

    void OnFindLeaderboard(LeaderboardFindResult_t *p, bool bIOFailure) {
        if (bIOFailure || !p->m_bLeaderboardFound) {
            g_leaderboard = 0;
            if (g_lb_found_cb) g_lb_found_cb(false);
            return;
        }

        g_leaderboard = p->m_hSteamLeaderboard;
        if (g_lb_found_cb) g_lb_found_cb(true);
    }
} g_lb_find;

class LeaderboardUploadResult {
public:
    CCallResult<LeaderboardUploadResult, LeaderboardScoreUploaded_t> m_call;

    void OnUploadScore(LeaderboardScoreUploaded_t *p, bool bIOFailure) {
        if (bIOFailure || !p->m_bSuccess) {
            if (g_lb_uploaded_cb) g_lb_uploaded_cb(false, -1);
            return;
        }

        if (g_lb_uploaded_cb)
            g_lb_uploaded_cb(true, p->m_nGlobalRankNew);
    }
} g_lb_upload;

class LeaderboardDownloadResult {
public:
    CCallResult<LeaderboardDownloadResult, LeaderboardScoresDownloaded_t> m_call;

    void OnDownloadScore(LeaderboardScoresDownloaded_t *p, bool bIOFailure) {
        if (bIOFailure || p->m_cEntryCount <= 0) {
            if (g_lb_downloaded_cb) g_lb_downloaded_cb(-1, -1);
            return;
        }

        LeaderboardEntry_t entry;
        SteamUserStats()->GetDownloadedLeaderboardEntry(p->m_hSteamLeaderboardEntries, 0, &entry, nullptr, 0);

        if (g_lb_downloaded_cb)
            g_lb_downloaded_cb(entry.m_nScore, entry.m_nGlobalRank);
    }
} g_lb_download;

// C API

extern "C" void steam_find_leaderboard(const char *name) {
    if (!g_steam_ok) return;

    SteamAPICall_t call = SteamUserStats()->FindLeaderboard(name);
    g_lb_find.m_call.Set(call, &g_lb_find, &LeaderboardFindResult::OnFindLeaderboard);
}

extern "C" void steam_upload_score(int score) {
    if (!g_steam_ok || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->UploadLeaderboardScore(
        g_leaderboard,
        k_ELeaderboardUploadScoreMethodKeepBest,
        score,
        nullptr,
        0
    );

    g_lb_upload.m_call.Set(call, &g_lb_upload, &LeaderboardUploadResult::OnUploadScore);
}

extern "C" void steam_download_score(void) {
    if (!g_steam_ok || g_leaderboard == 0) return;

    SteamAPICall_t call = SteamUserStats()->DownloadLeaderboardEntries(
        g_leaderboard,
        k_ELeaderboardDataRequestGlobalAroundUser,
        -1, 1
    );

    g_lb_download.m_call.Set(call, &g_lb_download, &LeaderboardDownloadResult::OnDownloadScore);
}

// Callback setters
extern "C" void steam_set_leaderboard_found_callback(steam_leaderboard_found_cb cb) {
    g_lb_found_cb = cb;
}

extern "C" void steam_set_leaderboard_uploaded_callback(steam_leaderboard_uploaded_cb cb) {
    g_lb_uploaded_cb = cb;
}

extern "C" void steam_set_leaderboard_downloaded_callback(steam_leaderboard_downloaded_cb cb) {
    g_lb_downloaded_cb = cb;
}

extern "C" bool steam_is_initialized(void) {
    return g_steam_ok;
}

*/
