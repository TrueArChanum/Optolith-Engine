
//  game_state.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef GAME_STATE_H
#define GAME_STATE_H

#include "config.h"
#include "types.h"
#include "main_menu.h"
#include "dialog_box.h"
#include "question_menu.h"
#include "vendor_menu.h"
#include "shop_menu.h"
#include "boulder.h"
#include "day_night.h"
#include "spell_types.h"
#include "loot_container.h"
#include "house.h"
#include "InputManager.h"

enum {
    MAX_CAVE_LEVELS      = 4,

    MAX_LOOT_CONTAINERS  = 16,
    MAX_INTERACTABLES    = 32,   // Vendors(🧓 Bourbon + 🧔 Franz + 🧙 Priscilla) + Loot

    MAX_BOULDERS         = 64,
    MAX_UNITS            = 255,  // should match MAX_KAEMPFER in rules.h!
    MAX_ENEMIES          = 128,
    MAX_BOSSES           = 11,   // 1 Kraken 🐙 + 4 tentacle 🪼 + 4 arm 🪼 + Succubus 😈 + Shaia 🌹 = 11

    MAX_TRACK_NAME_LEN   = 32    // Music
};

struct SpriteSheet;
typedef struct SpriteSheet SpriteSheet;

typedef struct {
    int x, y;
} StairPosition;

typedef struct {
    StairPosition up;
    StairPosition down;
} CaveLevelMeta;

typedef enum {
    TARGETING_NONE,
    TARGETING_WEAPON,
    TARGETING_SPELL,
    TARGETING_SNIPE
} TargetingMode;

// 🎵 Music playback
typedef struct {
    char current_track[MAX_TRACK_NAME_LEN];  // persistent: what’s playing now
    int loops_remaining;                     // how many times to replay before switching
    bool music_active;                       // flag for callback safety
} MusicState;

typedef struct AmbientSoundSet {
    const char* sounds[4];   // up to 4 sound names
    int count;
    uint32_t lastPlayTime;
    uint32_t cooldownMs;
} AmbientSoundSet;

// 🛍️ wrapper for NPCs
typedef enum {
    INTERACTABLE_VENDOR,
    INTERACTABLE_LOOT,      //used in update_interactable_proximity
    INTERACTABLE_CONTAINER //Loot container
    // Add more types as needed
} InteractableType;

typedef struct {
    bool active;
    InteractableType type;
    VendorType vendor_type;
    Kaempfer npc;
    Unit unit;
    SpriteSheet* sprite_sheet;
    Item inventory[MAX_BACKPACK_ITEMS];
    int inventory_count;
    bool interacted;
    RNG rng;

    // 🎵 Ambient chatter
    const char* ambient_sounds[4];
    int ambient_sound_count;
    uint32_t lastAmbientSoundTime;
    uint32_t ambientCooldownMs;
} InteractableNPC;

// 🧠 GameState master struct
typedef struct GameState {
    // 🧍 Actors
    Kaempfer* player;
    Kaempfer* enemies;
    Unit player_unit;
    Unit enemy_units[MAX_ENEMIES];
    uint8_t enemy_count;

    // 🧓 Vendors, Loot
    InteractableNPC interactables[MAX_INTERACTABLES];
    int active_interactable_index; // NOTE: used to open context-appropriate menu
    bool selected_target_is_vendor;
    LootContainer loot_containers[MAX_LOOT_CONTAINERS];
    int loot_container_count;

    // ▶️ Game Flow
    GameStateManager* manager;

    bool running;
    bool action_confirmed;
    bool target_confirm_requested;
    bool suspended;         // if QUIT button is pressed
    bool game_over;         //💀
    bool game_victory;      //🏆
    bool pending_victory;   //🏆
    bool return_to_menu;

    // 🖼️ UI State
    bool look_mode_active;
    bool zustand_visible;
    int look_mode_page;
    char statusNotification[64];
    char lastErrorText[64];
    Uint32 notif_end_time;
    uint32_t notifTimer;
    Uint32 last_error_feedback_time;
    Uint32 last_move_time;
    Uint32 last_scroll_time;
    Uint32 last_manual_scroll_time;
    uint32_t frame;
    int message_scroll;
    bool message_scroll_locked;
    bool menu_reopen_blocked;
    Uint32 menu_reopen_blocked_until;

    // 🎮 Controls
    Direction facing;
    Direction target_dir;
    Direction last_input_direction;
    Direction last_target_dir;
    bool player_moved_since_last_target;
    Kaempfer* look_target; // for Mouse "Look Cursor"

    // 📋 Menus
    MenuState menu_state;
    SubMenuState submenu_state;
    EquipMenu equip_menu;
    DialogBox dialog_box;
    QuestionMenu question_menu;
    VendorMenu vendor_menu;
    ShopMenu shop_menu;
    SellMenu sell_menu;
    MainMenu main_menu;
    Uint32 main_menu_opened_at;
    ItemUsageMode menu_usage_mode;
    InputManager input;
    Uint32 vendor_menu_opened_at;
    Uint32 backpack_menu_opened_at;
    Uint32 item_menu_opened_at;
    Uint32 dialog_opened_at;

    // ⚔️ Combat
    MenuOption combat_selected_action;
    uint8_t selected_target_index;
    uint8_t zone_selected;
    TargetingMode targeting_mode;

    // 🎒 Inventory
    Item backpack[MAX_BACKPACK_ITEMS];
    int backpack_count;
    DiscardPrompt discard_prompt;

    // ✨ Magic System
    Spell spells[SPELL_COUNT];  // 🔮 spell slots
    SpellEffectFn selected_spell_effect;
    Spell active_spell_definition;

    // 🎵 Music
    MusicState music;
    bool defeat_audio_triggered;
    bool victory_audio_triggered;

    // 🌙 Day/Night Cycle
    Phase time_phase;

    // 🪨 Environmental Objects
    Boulder boulders[MAX_BOULDERS];
    int boulder_count;
    uint32_t last_chunk_update_frame;

    // 🧍 Render Units
    Unit units[MAX_UNITS];

    // 🐙 Boss
    BossUnit bosses[MAX_BOSSES];
    int boss_count;
    bool selected_target_is_boss;
    bool kraken_defeated;

    bool game_over_state_pushed;    // RIP for screen

    // 🏚️ House
    House* village_house;
    House* basement_house;
    int last_stair_x;
    int last_stair_y;
    bool stair_cooldown; // Obsolete?
    // 🕳️ Cave
    House* cave;
    bool is_in_cave;
    bool is_in_handcrafted_cave;
    int current_cave_level;
    House* cave_levels[MAX_CAVE_LEVELS];
    CaveLevelMeta cave_meta[MAX_CAVE_LEVELS];

    // 🪜 Warp delay system
    bool warp_pending;
    Uint32 warp_timer;
    HouseTileType pending_stair_type;
    int pending_from_x;
    int pending_from_y;
    bool warp_active;  // ✅ Prevents retriggering during delay
    bool warp_transition_mask;
    Uint32 warp_transition_start;

    // ⚡ Dash
    bool dash_requested;

} GameState;

int play_sound_near_player(GameState* state, int x, int y, const char* name);
void update_ambient_sounds(GameState* game);

// 🔧 Lifecycle
GameState* game_state_create(void);
void game_state_destroy(GameState* state);
void init_combat_state(GameState* state);
void trigger_error_feedback(GameState* state, const char* msg);
void update_interactable_proximity(GameState* state);

// 🔮 Get Spells via Item: Codex
void update_spell_slots_from_codex(GameState* state);

void set_game_state(GameState* state);
GameState* get_game_state(void);

void spawn_test_chest(GameState* state, int x, int y);
void spawn_game_console(GameState* state, int x, int y);
void spawn_chess_table(GameState* state, int tx, int ty);

void launch_wurm_game(GameStateManager* gsm);
void launch_chess_intro(GameStateManager* manager);
void launch_metzler(GameStateManager* gsm);

#endif // GAME_STATE_H
