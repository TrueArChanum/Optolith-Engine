
//  rules.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef RULES_H
#define RULES_H

#include "spell_types.h"
#include "movement.h"
#include "terrain_types.h"
#include "affiliation_types.h"  // ✅ AffiliationMatrix
#include "alignment.h"

enum {
    MAX_NAME_LEN          =  10, // Hero name limited to 8 chars + null terminator + strlen?
    MAX_RUESTUNGEN        =   8,
    MAX_EFFECTS_PER_TYPE  =   6,
    MAX_ZONEN             =  20,

    MAX_KRAFT_DESC        =   7,
    MAX_GESCHW_DESC       =   8,
    MAX_WAFFEN_DESC       =   7,
    MAX_KONSTITUTION_DESC =  20,

    MAX_SPELLS            =   4,  // ✨

    MAX_KAEMPFER          = 255 // Personal Hostility Memory ; Matches MAX_UNITS
};

/*
 * 🧠 ID Ranges — must not overlap!
 * --------------------------------
 *  0     = Player
 *  1–127 = Enemies
 * 128–159 = Bosses
 * 160–191 = Vendors
 * 192–223 = Loot Containers
 * 224–254 = Reserved (summons, pets, etc.)
 * 255     = Invalid / Sentinel
 */

#define KRAFT_DESC_COUNT         (sizeof(KraftBeschreibung) / sizeof(KraftBeschreibung[0]))
#define GESCHW_DESC_COUNT        (sizeof(GeschwindigkeitBeschreibung) / sizeof(GeschwindigkeitBeschreibung[0]))
#define WAFFEN_DESC_COUNT        (sizeof(WaffenfertigkeitBeschreibung) / sizeof(WaffenfertigkeitBeschreibung[0]))
#define KONSTITUTION_DESC_COUNT  (sizeof(KonstitutionBeschreibung) / sizeof(KonstitutionBeschreibung[0]))

struct Item;
typedef struct Item Item;

typedef struct GameState GameState;

typedef enum MenuState {
    MENU_CLOSED = 0,
    MENU_ACTIVE,
    TARGETING,
    ZONE_SELECTING,
    MENU_MAIN,
    MENU_MAGIC,
    MENU_ITEM,
    MENU_EQUIP,
    MENU_ARMOUR,
    MENU_VENDOR,
    MENU_SHOP,
    MENU_DIALOG,
    MENU_QUESTION,
    MENU_BACKPACK,
    MENU_SELL,
    MENU_STOCK,
    MENU_MAGIC_LEVEL_SELECT
} MenuState;

// 🔹 Menu Options
typedef enum MenuOption {
    MENU_NONE = -1,   // ✅ Add this as a safe default
    ATTACK = 0,
    MAGIC,
    ITEM,
    SNIPE,
    TACTIC,

    TALK,
    SEARCH,

    USE,
    ITEM_EQUIP,
    ARMOUR_EQUIP,  // 💡 represents item submenu trigger for armour
    DISCARD,
    GIVE,

    SPELL_SLOT_1,
    SPELL_SLOT_2,
    SPELL_SLOT_3,
    SPELL_SLOT_4,

    BUY,
    SELL,
    DEAL,
    STOCK,    // replaced REPAIR,

    YES,
    NO
} MenuOption;

typedef enum {
    C_UNVERLETZT = 0,  // 🟢 No injury
    C_KRATZER,         // 🟢 Scratch
    C_VERLETZUNG,      // 🔵 Injury
    C_WUNDE,           // 🟡 Severe Wound
    C_KRT_WUNDE,       // 🟠 Grave Wound
    C_FAT_WUNDE,       // 🔴 Mortal Wound
    C_VER_WUNDE,       // ⚫ Fatal Wound
    C_COUNT
} Condition;

typedef enum {
    TZ_LINKER_FUSS = 0, TZ_RECHTER_FUSS,
    TZ_LINKES_SCHIENE, TZ_RECHTES_SCHIENE,
    TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL,
    TZ_LINKER_OBERARM, TZ_RECHTER_OBERARM,
    TZ_LINKER_UNTERARM, TZ_RECHTER_UNTERARM,
    TZ_LINKE_HAND, TZ_RECHTE_HAND,
    TZ_LINKE_SCHULTER, TZ_RECHTE_SCHULTER,
    TZ_BRUST, TZ_RUECKEN,
    TZ_BAUCH, TZ_SCHADEL,
    TZ_GESICHT, TZ_HALSKANAL,
    TZ_COUNT
} Trefferzone;

typedef enum {
    // 🪨 Solid
    E_BLAUER_FLECK, E_PRELLUNG, E_PLATZWUNDE, E_KNOCHENBRUCH, E_ZERSPLITTERT, E_ZERSTOERT,
    E_PIEKSER, E_STICH, E_DURCHBOHRUNG, E_AUFPIESS, E_PFAEHLUNG, E_VERNICHTUNG,
    E_SCHRAMME, E_SCHNITTWUNDE, E_TIEFER_SCHNITT, E_ZERFETZUNG, E_ZERTEILUNG, E_RUPTUR,
    // 🔥 Plasma
    E_SENGEN, E_VERBRENNUNG, E_KAUTERISIERUNG, E_VERKOHUNG, E_VERASCHUNG, E_ATOMISIERUNG,

    E_OK
} Effect;

typedef struct Waffe {
    const char* name;
    Schadentyp typ;
    int8_t bonusSchaden;
    uint8_t diceType;
    uint8_t rangeMin;
    uint8_t rangeMax;
    const char* projectileType;
    const char* attackSound;
    int sprite_index;
} Waffe;

typedef struct {
    Trefferzone zone;
    Condition condition;
    Effect effect;
    uint16_t baseDamage;
    int16_t bonusDamage;
    uint16_t effectiveDamage;
    uint8_t armorProtection;
    bool critical;
    bool patzer;
    bool getroffen;

    char statusText[192];
    char zoneName[32];
    char conditionName[32];
    char effectName[32];
} AttackResult;

typedef struct {
    const char* name;
    uint8_t trauma;
    uint8_t schnitt;
    uint8_t stich;
    Trefferzone zonen[MAX_ZONEN];
    uint8_t zonenAnzahl;
    int sprite_index;
} RuestungsElement;

// TODO: Semantic grouping & optimize memory alignment (padding!)
// ⚔️ A combat + stats + AI + equipment + RPG logic container.
typedef struct Kaempfer {
    const char* name;   // TODO "const"
    bool owns_name;
    bool owns_self;  // ✅ New flag to track heap ownership
    uint8_t id;  // Unique identifier for hostility tracking — see ID ranges in rules.h
    uint8_t Kraft;
    uint8_t Geschwindigkeit;
    uint8_t Waffenfertigkeit;
    uint8_t Konstitution;
    uint8_t baseDefense; // e.g. 12 = 12%
    Condition zonenZustand[TZ_COUNT];
    Effect zonenEffekt[TZ_COUNT];
    bool active;
    uint32_t attackCooldown;
    int gold;
    int clanker_shares;
    uint32_t xp;
    uint8_t level;
    Uint32 regenerationTimer; // tracks time since last natural heal
    bool istBewusstlos;
    bool istTot;

    Position position;

    MovementMode movementMode;
    RNG rng; // 🎲 Personal RNG stream
    Alignment alignment;  // 🧠 Moral compass
    // 🔥
    uint8_t plasmaResistance;
    // Gear
    Schadentyp schadentyp;
    Waffe waehlteWaffe;
    RuestungsElement ruestung[MAX_RUESTUNGEN];
    const RuestungsElement* ruestung_ptr[MAX_RUESTUNGEN];   // TODO "const"
    bool owns_ruestung[MAX_RUESTUNGEN];
    uint8_t ruestungAnzahl;
    Item* equippedAccessory;
    const Waffe* currentWeaponPtr;  // TODO "const"
    bool owns_weapon;
    // AI
    uint8_t aiCooldown;
    Uint32 pushCooldown; // measured in frames (e.g. 15 = 250ms at 60fps)
    bool isRetreating;
    int reactionDelayFrames; // e.g. 15 frames = 250ms at 60fps
    uint8_t baseAiDelay;
    uint8_t movementDelayFactor;
    AffiliationMatrix affiliations;
    Faction faction;
    bool personallyHostileTo[MAX_KAEMPFER];
    Kaempfer* lastAttacker;
    // Monster
    MonsterType monster_type; // 🧟 Track origin for loot & XP
    uint32_t xp_reward; // 🧠 Individual XP reward
    // Hero
    Species species;
    HeroClass hero_class;
    Gender gender;
    bool canCrawlOnLand;  // 🧜‍♀️ Meermaid-only flag
    bool species_bonus_applied; // 🛸 Pegasus-only flag
    bool is_preview; // 🛸 🧜‍♀️ flag to disable the message spam
    // 🧬 Caster Eligibility ✨ Magic System
    bool isCaster;
    uint8_t maxSpellLevel;
    Spell spells[MAX_SPELLS];
    uint32_t spellCooldowns[MAX_SPELLS];
    uint32_t sharedSpellCooldowns[SPELL_COUNT];  // cooldown per spell type for AI
    // ⚡ Dash state
    bool isDashing;           // true while dash is active
    Uint32 dash_active_until; // SDL_GetTicks() timestamp when dash buff expires
    bool dash_on_cooldown;
    Uint32 dash_cooldown_until;
    // Sound
    uint32_t lastAmbientSoundTime;
    uint32_t ambientCooldownMs;
    int ambientChannel;

} Kaempfer;

Waffe* get_equipped_weapon(Kaempfer* fighter);

Kaempfer* get_actor_at_tile(GameState* state, int tx, int ty);

bool checkBesiegt(Kaempfer* k, bool grant_xp);

uint8_t get_terrain_defense_multiplier(TerrainType terrain, MovementMode mode);
void apply_default_defense(Kaempfer* k);
uint8_t calc_effective_defense(const Kaempfer* k);

AttackResult fuehreAngriffMitErgebnis(Kaempfer* angreifer,
                                      Kaempfer* ziel,
                                      bool gezielt,
                                      Trefferzone manuelleZone,
                                      uint8_t trefferwurf,
                                      Schadentyp schadentyp,
                                      uint8_t diceType,
                                      uint8_t bonusDamage);

bool handle_combat_action(GameState* state, int px, int py, Direction facing, MenuOption selected);

Condition calcCondition(uint16_t effektiverSchaden, uint8_t Konstitution, bool critical);
Effect getEffect(Schadentyp typ, Condition cond, bool isCritical);
uint8_t berechneRuestungsschutz(const Kaempfer* ziel, Trefferzone zone, Schadentyp typ);

void get_effective_weapon_range(const Kaempfer* k,
                                TerrainType terrain,
                                int darknessRadius,
                                uint8_t* outMin,
                                uint8_t* outMax);

bool kannAngreifen(const Kaempfer* k);
bool kannLaufen(const Kaempfer* k);

extern const Effect effectTable[ST_COUNT][C_COUNT];
extern const char* zoneNames[TZ_COUNT];
extern const char* conditionNames[C_COUNT];
extern const char* effectNames[];
extern const Waffe waffen[];
extern const int numWaffen;
extern const RuestungsElement ruestungsteile[];
extern const int numRuestung;

uint32_t get_attack_cooldown_duration(uint8_t geschwindigkeit);
uint32_t get_attack_cooldown_duration_for_kaempfer(const Kaempfer* k);
void update_kaempfer_cooldown(Kaempfer* k, uint32_t delta_time);
void update_cooldowns(GameState* state, uint32_t delta_time);
bool is_attack_cooldown_ready(Kaempfer* k);
uint32_t get_spell_cooldown(Kaempfer* k, uint8_t spell_level);
bool is_spell_ready(Kaempfer* k, int spell_index);

Condition escalateCondition(Condition current);
int condition_severity(Condition c);
void apply_wound(Kaempfer* k, Trefferzone zone, Condition new_cond, Schadentyp typ, bool critical);

void heal_actor(Kaempfer* k, uint8_t amount);
void heal_zone(Kaempfer* k, Trefferzone zone);
void tick_regeneration(Kaempfer* k, Uint32 delta_time_ms);
bool is_fatal_wound(Condition cond);

void free_kaempfer(Kaempfer* k);
void safe_free(void** ptr);
void free_unit(Unit* u);

// 🧠 Attribute Descriptions
const char* getKraftBeschreibung(uint8_t value);
const char* getGeschwBeschreibung(uint8_t value);
const char* getWaffenBeschreibung(uint8_t value);
const char* getKonstitutionBeschreibung(uint8_t value);

void equip_manica(Kaempfer* k);

#endif // RULES_H

