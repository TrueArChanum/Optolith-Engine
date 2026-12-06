
//  shaia_rules.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "shaia_attacks.h"
#include "math_utils.h"
#include <SDL2/SDL_stdinc.h>
#include <stdint.h>
#include <stdbool.h>

enum {
    MAX_ARMORS                  =  8,
    MAXIMUM_EFFECTS_PER_TYPE    =  6,
    MAX_ZONES                   = 20,

    MAX_STRENGTH_DESC           =  7,
    MAX_SPEED_DESC              =  8,
    MAX_WEAPON_DESC             =  7,
    MAX_CONSTITUTION_DESC       = 20,
};

#define STRENGTH_DESC_COUNT     (sizeof(StrengthDescription) / sizeof(StrengthDescription[0]))
#define SPEED_DESC_COUNT        (sizeof(SpeedDescription) / sizeof(SpeedDescription[0]))
#define WEAPON_DESC_COUNT       (sizeof(WeaponSkillDescription) / sizeof(WeaponSkillDescription[0]))
#define CONSTITUTION_DESC_COUNT (sizeof(ConstitutionDescription) / sizeof(ConstitutionDescription[0]))

typedef enum {
    C_UNINJURED = 0,
    C_SCRATCH,
    C_INJURY,
    C_WOUND,
    C_GRAVE_WOUND,
    C_MORTAL_WOUND,
    C_FATAL_WOUND,
    C_COUNT_SHAIA
} ShaiaCondition;

typedef enum {
    Z_LEFT_FOOT = 0, Z_RIGHT_FOOT,
    Z_LEFT_SHIN, Z_RIGHT_SHIN,
    Z_LEFT_THIGH, Z_RIGHT_THIGH,
    Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
    Z_LEFT_FOREARM, Z_RIGHT_FOREARM,
    Z_LEFT_HAND, Z_RIGHT_HAND,
    Z_LEFT_SHOULDER, Z_RIGHT_SHOULDER,
    Z_CHEST, Z_BACK,
    Z_ABDOMEN, Z_SKULL,
    Z_FACE, Z_NECK,
    Z_COUNT
} ShaiaHitZone;

typedef enum {
    // Solid
    E_BRUISE, E_CONTUSION, E_LACERATION, E_BONE_BREAK, E_SHATTERED, E_DESTROYED,
    E_PRICK, E_STAB, E_IMPALEMENT, E_SKEWER, E_PIERCING, E_ANNIHILATION,
    E_SCRAPE, E_CUT, E_DEEP_CUT, E_RIP, E_DISMEMBER, E_RUPTURE,
    // Plasma
    E_SINGE, E_BURN, E_CAUTERIZATION, E_CHAR, E_ASH, E_ATOMIZE,

    E_OK_SHAIA
} ShaiaEffect;

typedef enum ShaiaDamageType {
    // 🪨 Solid (Blunt, Lethal Piercing, Cutting)
    DT_BLUNT = 0,        // Blunt force
    DT_LETHAL,           // Lethal piercing/stabbing
    DT_CUT,              // Cutting/slashing
    // 🧊 Fluid (Acid?); unused
    //DT_FLUID,
    // 🎈 Gas (Poison cloud, CO₂ smoke?); unused
    //DT_GAS,
    // 🔥 Plasma (Fire, lightning, high‑energy effects)
    DT_PLASMA,
    DT_COUNT
} ShaiaDamageType;

typedef struct ShaiaWeapon {
    const char* name;
    ShaiaDamageType type;
    int8_t bonusDamage;
    uint8_t diceType;
    uint8_t rangeMin;
    uint8_t rangeMax;
    const char* projectileType;
    const char* attackSound;
    int sprite_index;
} ShaiaWeapon;

typedef struct {
    ShaiaHitZone zone;
    ShaiaCondition condition;
    ShaiaEffect effect;
    uint16_t baseDamage;
    int16_t bonusDamage;
    uint16_t effectiveDamage;
    uint8_t armorProtection;
    bool critical;
    bool fumble;
    bool hit;

    char statusText[192];
    char zoneName[32];
    char conditionName[32];
    char effectName[32];
} ShaiaAttackResult;

typedef struct ShaiaArmorElement {
    const char* name;
    uint8_t blunt;
    uint8_t cut;
    uint8_t pierce;
    ShaiaHitZone zones[MAX_ZONES];
    uint8_t zoneCount;
    int sprite_index;
} ShaiaArmorElement;

typedef struct Entity Entity;  // forward declaration

ShaiaHitZone roll_zone_upper(void);
ShaiaHitZone roll_zone_lower(void);
ShaiaHitZone roll_zone_for_coarse(HurtZone coarse);

ShaiaWeapon* shaia_get_equipped_weapon(Entity* entity);

bool checkDefeated(Entity* e, bool grant_xp);

ShaiaAttackResult performAttackWithResult(Entity* attacker,
                                     Entity* target,
                                     bool aimed,
                                     ShaiaHitZone manualZone,
                                     uint8_t hitRoll,
                                     ShaiaDamageType damageType,
                                     uint8_t diceType,
                                     uint8_t bonusDamage);

extern const ShaiaEffect shaia_effect_table[DT_COUNT][C_COUNT_SHAIA];
extern const char* ShaiaZoneNames[Z_COUNT];
extern const char* ShaiaConditionNames[C_COUNT_SHAIA];
extern const char* ShaiaEffectNames[];
extern const ShaiaWeapon weapons[];
extern const int numWeapons;
extern const ShaiaArmorElement armorParts[];
extern const int numArmor;

void shaia_tick_regeneration(Entity* e, Uint32 delta_time_ms);
int shaia_condition_severity(ShaiaCondition c);
bool shaia_equip_armor(Entity* e, int armor_index);
