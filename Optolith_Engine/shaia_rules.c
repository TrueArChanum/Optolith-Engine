
//  shaia_rules.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "shaia_rules.h"
#include "shaia_attacks.h"
#include "shaia_game.h"
//#include "SDL.h"

#define HALF(x)       ((x) >> 1)
#define DOUBLE(x)     ((x) << 1)
#define SAFE_SUB(a,b) ((a) > (b) ? (a) - (b) : 0)

const ShaiaEffect shaia_effect_table[DT_COUNT][C_COUNT_SHAIA] = {
    // 🪨 DT_BLUNT
    { E_BRUISE, E_CONTUSION, E_LACERATION, E_BONE_BREAK, E_SHATTERED, E_DESTROYED },

    // 🪨 DT_LETHAL
    { E_PRICK, E_STAB, E_IMPALEMENT, E_SKEWER, E_PIERCING, E_ANNIHILATION },

    // 🪨 DT_CUT
    { E_SCRAPE, E_CUT, E_DEEP_CUT, E_RIP, E_DISMEMBER, E_RUPTURE },

    // 🔥 DT_PLASMA
    { E_SINGE, E_BURN, E_CAUTERIZATION, E_CHAR, E_ASH, E_ATOMIZE }
};

static ShaiaHitZone upperZones[] = {
    Z_SKULL, Z_FACE, Z_NECK,
    Z_CHEST, Z_BACK,
    Z_LEFT_SHOULDER, Z_RIGHT_SHOULDER,
    Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM
};

static ShaiaHitZone lowerZones[] = {
    Z_ABDOMEN,
    Z_LEFT_FOREARM, Z_RIGHT_FOREARM,
    Z_LEFT_HAND, Z_RIGHT_HAND,
    Z_LEFT_THIGH, Z_RIGHT_THIGH,
    Z_LEFT_SHIN, Z_RIGHT_SHIN,
    Z_LEFT_FOOT, Z_RIGHT_FOOT
};

const char* ShaiaZoneNames[Z_COUNT] = {
    "Left Foot", "Right Foot", "Left Shin", "Right Shin",
    "Left Thigh", "Right Thigh", "Left Upper Arm", "Right Upper Arm",
    "Left Forearm", "Right Forearm", "Left Hand", "Right Hand",
    "Left Shoulder", "Right Shoulder", "Chest", "Back",
    "Abdomen", "Skull", "Face", "Neck"
};

const char* ShaiaConditionNames[C_COUNT_SHAIA] = {
    "Uninjured",
    "Scratch", "Injury", "Severe Wound", "Grave Wound", "Mortal Wound", "Fatal Wound"
};

const char* ShaiaEffectNames[] = {
    // 🪨 Solid
    "Bruise", "Contusion", "Gash", "Fracture", "Shattered", "Destroyed",
    "Pinch", "Prickle", "Pierced", "Impaled", "Skewered", "Annihilated",
    "Graze", "Cut", "Deep Cut", "Ripped", "Severed", "Ruptured",
    // 🔥 Plasma
    "Singed", "Burned", "Cauterized", "Charred", "Ashen", "Atomized",

    "OK"
};

/* NOTE: unused

static const char* StrengthDescription[] = {
    "Guinea Pig", "Toddler", "Waifu", "Loadbearer", "Gladiator", "Titan",
    "Superhuman", "Prime"
};

static const char* SpeedDescription[] = {
    "Statue", "Snail", "Turtle", "Marmot", "Sprinter",
    "Ninja", "Panther", "Superhuman", "Omega"
};

static const char* WeaponSkillDescription[] = {
    "Untrained", "Rookie", "Novice", "Adept",
    "Veteran", "Master", "Grandmaster", "Legend"
};

static const char* ConstitutionDescription[] = {
    "Corpse", "Wet Tissue", "Paper-Thin", "Dust Bunny",
    "Soap Bubble", "Soft", "Squishy", "Fragile", "Tender",
    "Tough", "Robust", "Ironclad", "Unyielding", "Bulwark",
    "Titanium", "Juggernaut", "Adamantine", "Zortrium",
    "Orichalcum", "Xentronium", "Raumschiff Enterprise"
};

static const char* getStrengthDescription(uint8_t value) {
    return StrengthDescription[(value > MAX_STRENGTH_DESC) ? MAX_STRENGTH_DESC : value];
}

static const char* getSpeedDescription(uint8_t value) {
    return SpeedDescription[(value > MAX_SPEED_DESC) ? MAX_SPEED_DESC : value];
}

static const char* getWeaponSkillDescription(uint8_t value) {
    return WeaponSkillDescription[(value > MAX_WEAPON_DESC) ? MAX_WEAPON_DESC : value];
}

static const char* getConstitutionDescription(uint8_t value) {
    return ConstitutionDescription[(value > MAX_CONSTITUTION_DESC) ? MAX_CONSTITUTION_DESC : value];
}
*/

// 🎲 Global RNG range helper — uses world_rng
static inline uint32_t rng_range_global(uint32_t max) {
    return rng_range(&world_rng, max);
}

ShaiaHitZone roll_zone_upper(void) {
    int n = sizeof(upperZones) / sizeof(upperZones[0]);
    return upperZones[rng_range_global(n)];
}

ShaiaHitZone roll_zone_lower(void) {
    int n = sizeof(lowerZones) / sizeof(lowerZones[0]);
    return lowerZones[rng_range_global(n)];
}

ShaiaHitZone roll_zone_for_coarse(HurtZone coarse) {
    return (coarse == HURT_UPPER) ? roll_zone_upper() : roll_zone_lower();
}


static uint8_t calculateArmorProtection(const Entity* target, ShaiaHitZone zone, ShaiaDamageType type) {
    uint8_t sum = 0;

    for (uint8_t i = 0; i < target->armorCount; ++i) {
        const ShaiaArmorElement* a = &target->armor[i];

        for (uint8_t j = 0; j < a->zoneCount; ++j) {
            if (a->zones[j] == zone) {
                switch (type) {
                    case DT_BLUNT:  sum += a->blunt;  break;
                    case DT_CUT:    sum += a->cut;    break;
                    case DT_LETHAL: sum += a->pierce; break;
                    default: break;
                }
                break;
            }
        }
    }

    return sum;
}

static ShaiaCondition calcCondition(uint16_t effectiveDamage, uint8_t constitution, bool critical) {
    if (critical && effectiveDamage > DOUBLE(constitution)) return C_FATAL_WOUND;
    if (effectiveDamage > DOUBLE(constitution))             return C_MORTAL_WOUND;
    if (effectiveDamage > constitution)                     return C_GRAVE_WOUND;
    if (effectiveDamage == constitution)                    return C_WOUND;
    if (effectiveDamage > HALF(constitution))               return C_INJURY;
    return C_SCRATCH;
}

static ShaiaEffect getEffect(ShaiaDamageType type, ShaiaCondition cond, bool isCritical) {
    if (cond <= C_UNINJURED || cond >= C_COUNT_SHAIA) return E_OK_SHAIA;

    uint8_t index = (uint8_t)(cond - 1);

    if (isCritical && index + 1 < MAXIMUM_EFFECTS_PER_TYPE) {
        index += 1;
    }

    return shaia_effect_table[type][index];
}

// Name, damageType, bonusDamage, diceType, rangeMin, rangeMax, projectileType, attackSound, sprite_index
const ShaiaWeapon weapons[] = {
    { "Fist",           DT_BLUNT,   1,  4, 1, 1, "fist",     "fist_punch",   128 },
    { "Fangs",          DT_BLUNT,   1,  8, 1, 1, "fangs",    "fangs_bite",   126 },
    { "Katana",         DT_CUT,     8,  8, 1, 1, "katana",   "slash_sound",  107 },
    { "Spear",          DT_LETHAL,  4, 10, 2, 2, "spear",    "spear_thrust",  74 },
    { "Flail",          DT_BLUNT,   1, 12, 2, 2, "flail",    "flail_crack",  102 },
    { "Bow",            DT_LETHAL,  5,  6, 3, 4, "arrow",    "arrow",         45 },
    { "Shuriken",       DT_CUT,     4,  4, 2, 3, "shuriken", "shuriken",     129 },
    { "Sword",          DT_CUT,     4,  6, 1, 1, "katana",   "slash_sound",   68 },
    { "Shield Charge",  DT_BLUNT,   0,  8, 1, 1, "fist",     "flail_crack",  128 },

};

const int numWeapons = sizeof(weapons) / sizeof(ShaiaWeapon);

// Name, blunt, cut, pierce, zones, zoneCount, sprite_index
const ShaiaArmorElement armorParts[] = {
    { "Padded Arming Cap", 4,  2,  2, {Z_SKULL, Z_NECK}, 2, 26 },
    { "Mail Coif",         0, 10,  5, {Z_SKULL, Z_NECK}, 2, 28 },
    { "Great Helm",        6, 14,  8, {Z_SKULL, Z_FACE}, 2, 25 },
    { "Manica",            2,  4,  2, {Z_LEFT_UPPER_ARM, Z_LEFT_SHOULDER}, 2, 30 },
    { "Cuirass",           8, 18, 13, {Z_CHEST, Z_BACK, Z_ABDOMEN}, 3, 31 },
    { "Hauberk",           0, 16,  9,
        { Z_LEFT_THIGH, Z_RIGHT_THIGH, Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
            Z_LEFT_FOREARM, Z_RIGHT_FOREARM, Z_LEFT_HAND, Z_RIGHT_HAND,
            Z_LEFT_SHOULDER, Z_RIGHT_SHOULDER, Z_CHEST, Z_BACK, Z_ABDOMEN },
            13, 27
    },
    { "Chausses",          0, 10,  5,
        { Z_LEFT_FOOT, Z_RIGHT_FOOT, Z_LEFT_SHIN, Z_RIGHT_SHIN,
            Z_LEFT_THIGH, Z_RIGHT_THIGH },
            6, 11
    },
    { "Gambeson",          8,  4,  4,
        { Z_LEFT_THIGH, Z_RIGHT_THIGH, Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
            Z_LEFT_FOREARM, Z_RIGHT_FOREARM, Z_LEFT_HAND, Z_RIGHT_HAND,
            Z_LEFT_SHOULDER, Z_RIGHT_SHOULDER, Z_CHEST, Z_BACK, Z_ABDOMEN },
            13, 125
    },
    {
      "Skeleton Bones", // 🦴 natural skeleton protection
         0, // blunt
         3, // cut
         6, // pierce
        {
            Z_SKULL, Z_FACE, Z_NECK,
            Z_CHEST, Z_BACK, Z_ABDOMEN,
            Z_LEFT_SHOULDER, Z_RIGHT_SHOULDER,
            Z_LEFT_UPPER_ARM, Z_RIGHT_UPPER_ARM,
            Z_LEFT_FOREARM, Z_RIGHT_FOREARM,
            Z_LEFT_HAND, Z_RIGHT_HAND,
            Z_LEFT_THIGH, Z_RIGHT_THIGH,
            Z_LEFT_SHIN, Z_RIGHT_SHIN,
            Z_LEFT_FOOT, Z_RIGHT_FOOT
        },
        20,
        999 // TODO sprite_index placeholder
    }
};

const int numArmor = sizeof(armorParts) / sizeof(ShaiaArmorElement);

/* NOTE: unused
static bool legDisabled(const Entity* e, bool left) {
    return (
        e->zoneCondition[left ? Z_LEFT_FOOT : Z_RIGHT_FOOT] >= C_GRAVE_WOUND ||
        e->zoneCondition[left ? Z_LEFT_SHIN : Z_RIGHT_SHIN] >= C_GRAVE_WOUND ||
        e->zoneCondition[left ? Z_LEFT_THIGH : Z_RIGHT_THIGH] >= C_GRAVE_WOUND
    );
}

static bool canRun(const Entity* e) {
    bool leftBroken = legDisabled(e, true);
    bool rightBroken = legDisabled(e, false);

    return !(leftBroken && rightBroken);
}

static bool armDisabled(const Entity* e, bool left) {
    return (
        e->zoneCondition[left ? Z_LEFT_HAND : Z_RIGHT_HAND] >= C_GRAVE_WOUND ||
        e->zoneCondition[left ? Z_LEFT_FOREARM : Z_RIGHT_FOREARM] >= C_GRAVE_WOUND ||
        e->zoneCondition[left ? Z_LEFT_UPPER_ARM : Z_RIGHT_UPPER_ARM] >= C_GRAVE_WOUND
    );
}

static bool canAttack(const Entity* e) {
    return !(armDisabled(e, true) && armDisabled(e, false));
}*/

bool checkDefeated(Entity* e, bool grant_xp) {
    if (e->dead) return true;

    (void)grant_xp;

    // ☠️ Death by critical zone damage
    for (uint8_t i = 0; i < Z_COUNT; ++i) {
        ShaiaCondition c = e->zoneCondition[i];

        if (
            (i == Z_SKULL   && c >= C_MORTAL_WOUND) ||
            (i == Z_NECK    && c >= C_MORTAL_WOUND) ||
            (i == Z_CHEST   && c >= C_MORTAL_WOUND) ||
            (i == Z_ABDOMEN && c >= C_FATAL_WOUND)
        ) {
            e->dead = true;
            break;
        }

        // 😵 Face destroyed → unconscious + stun (but NOT death)
        if (i == Z_FACE && c >= C_FATAL_WOUND) {

            // Only trigger unconscious + stun ONCE
            if (!e->face_stun_triggered) {
                e->unconscious = true;
                e->face_stun_triggered = true;

                e->state = STATE_HITSTUN;
                e->hitstun_timer = 4.0f;
            }
            // After the first time, Face is destroyed but does NOT cause unconscious again; TODO reset "face_stun_triggered" when face is healed.
        }
    }

    // 💤 Cumulative trauma → death check
    uint8_t severeHits = 0;
    for (uint8_t i = 0; i < Z_COUNT; ++i) {
        if (e->zoneCondition[i] >= C_WOUND)
            severeHits++;
    }

    // If this feels too lethal, bump the threshold:
    // e.g. severeHits >= e->constitution * 2
    if (severeHits >= e->constitution && !e->dead) {
        e->dead = true;
    }

    // IMPORTANT: unconscious ≠ death
    return e->dead || e->unconscious;
}

int shaia_condition_severity(ShaiaCondition c) {
    switch (c) {
        case C_SCRATCH:     return 1;
        case C_INJURY:      return 2;
        case C_WOUND:       return 3;
        case C_GRAVE_WOUND: return 4;
        case C_MORTAL_WOUND:return 5;
        case C_FATAL_WOUND: return 6;
        default:            return 0;
    }
}

/* NOTE:
 * Normal hit to a zone with same-level wound → ❌ no change.
 * Critical hit to a zone with same-level wound → ✅ escalate by one level.
 * Critical hit to a zone with lower-level wound → ✅ escalate to calculated level or +1, whichever is higher.
 */
static ShaiaCondition escalateCondition(ShaiaCondition current) {
    if (current < C_FATAL_WOUND) {
        return (ShaiaCondition)(current + 1);
    }
    return current; // already max
}

// NOTE 🧬 For regeneration or targeted zone heals.
static void heal_zone(Entity* e, ShaiaHitZone zone) {
    ShaiaCondition current = e->zoneCondition[zone];

    // Only heal if there's an actual wound
    if (current > C_UNINJURED && current <= C_FATAL_WOUND) {
        ShaiaCondition healed_to = (ShaiaCondition)(current - 1);

        if (shaia_condition_severity(healed_to) >= 0 && healed_to <= C_FATAL_WOUND) {
            e->zoneCondition[zone] = healed_to;

            if (healed_to == C_UNINJURED) {
                e->zoneEffect[zone] = E_OK_SHAIA;
            } else {
                e->zoneEffect[zone] = getEffect(e->damageType, healed_to, false);
            }
        }
    }
}

// prevent natural healing for Fatal Wounds
static bool is_fatal_wound(ShaiaCondition cond) {
    return cond >= C_FATAL_WOUND;
}

// NOTE 🧬 Called via tick_regeneration(get_player(), delta_time); in game_loop
void shaia_tick_regeneration(Entity* e, Uint32 delta_time_ms) {
    if (e->constitution == 0) return;

    e->regenerationTimer += delta_time_ms;
    Uint32 interval = 128000 / e->constitution;

    if (e->regenerationTimer >= interval) {
        e->regenerationTimer = 0;

        int woundedZones[Z_COUNT];
        int count = 0;

        for (int i = 0; i < Z_COUNT; ++i) {
            ShaiaCondition cond = e->zoneCondition[i];
            if (cond > C_UNINJURED && !is_fatal_wound(cond)) {
                woundedZones[count++] = i;
            }
        }

        if (count > 0) {
            int index = rng_range(&e->rng, count);
            heal_zone(e, woundedZones[index]);
        }
    }
}

static void apply_wound(Entity* e, ShaiaHitZone zone, ShaiaCondition new_cond, ShaiaDamageType type, bool critical) {
    ShaiaCondition current = e->zoneCondition[zone];

    if (current == C_UNINJURED || new_cond > current) {
        ShaiaEffect new_eff = getEffect(type, new_cond, false);
        e->zoneCondition[zone] = new_cond;
        e->zoneEffect[zone] = new_eff;

    } else if (critical && new_cond <= current) {
        ShaiaCondition escalated = escalateCondition(current);
        ShaiaEffect escalated_eff = getEffect(type, escalated, false);
        e->zoneCondition[zone] = escalated;
        e->zoneEffect[zone] = escalated_eff;

    } else {
        // no change
    }
}

ShaiaAttackResult performAttackWithResult(Entity* attacker,
                                          Entity* target,
                                          bool aimed,
                                          ShaiaHitZone manualZone,
                                          uint8_t hitRoll,
                                          ShaiaDamageType damageType,
                                          uint8_t diceType,
                                          uint8_t bonusDamage) {

    ShaiaAttackResult result = {0};

    result.critical = false;
    result.hit      = false;

    // 🏹 choose zone
    //result.zone = aimed ? manualZone : manualZone; // TODO for now same; randomize later

    result.zone = aimed
    ? manualZone
    : (ShaiaHitZone)rng_range(&attacker->rng, Z_COUNT);

    snprintf(result.zoneName, sizeof(result.zoneName), "%s", ShaiaZoneNames[result.zone]);

    // 🎯 Critical threshold
    uint8_t critWindow = attacker->weaponSkill;
    result.critical    = (hitRoll <= critWindow);

    // 🛡️ Armor / resistance
    if (damageType == DT_PLASMA) {
        result.armorProtection = target->plasmaResistance;
    } else {
        result.armorProtection = calculateArmorProtection(target, result.zone, damageType);
    }

    // 🎲 Damage roll
    uint8_t diceCount = HALF(attacker->strength);
    if (diceCount == 0) diceCount = 1;
    if (diceType == 0)  diceType  = 1;

    result.bonusDamage = bonusDamage;
    result.baseDamage  = 0;

    for (uint8_t i = 0; i < diceCount; ++i)
        result.baseDamage += rng_range(&attacker->rng, diceType) + 1;

    // 💪 Power-based reduction
    if (attacker->strength == 0) {
        result.baseDamage = 0;
    } else if (attacker->strength == 1) {
        result.baseDamage /= 2;
    } else if (attacker->strength % 2 == 0 && attacker->strength >= 2) {
        result.baseDamage = SAFE_SUB(result.baseDamage, 1);
    }

    // 🧮 Final damage
    uint16_t rawDamage = result.baseDamage + result.bonusDamage;
    result.effectiveDamage = SAFE_SUB(rawDamage, result.armorProtection);

    // 🩸 Apply wound if damage penetrates
    if (result.effectiveDamage > 0) {
        result.condition = calcCondition(result.effectiveDamage,
                                         target->constitution,
                                         result.critical);

        apply_wound(target, result.zone, result.condition, damageType, result.critical);

        result.condition = target->zoneCondition[result.zone];
        result.effect    = target->zoneEffect[result.zone];
        result.hit       = true;

        snprintf(result.conditionName, sizeof(result.conditionName),
                 "%s", ShaiaConditionNames[result.condition]);

        snprintf(result.effectName, sizeof(result.effectName),
                 "%s", ShaiaEffectNames[result.effect]);

        target->lastAttacker = attacker;
    }

    const char* critText     = result.critical ? "CRITICAL! " : "";
    const char* attackerName = get_entity_name(attacker);
    const char* targetName   = get_entity_name(target);

    const char* weaponName   = attacker->currentWeaponPtr ? attacker->currentWeaponPtr->name : "Unarmed";

    if (result.hit) {
        snprintf(result.statusText, sizeof(result.statusText),
                 "%s%s attacks %s (%s) with %s → %s (%s), dmg %d (armor %d)",
                 critText,
                 attackerName,
                 targetName,
                 result.zoneName,
                 weaponName,
                 result.effectName,
                 result.conditionName,
                 result.effectiveDamage,
                 result.armorProtection
        );
    } else {
        snprintf(result.statusText, sizeof(result.statusText),
                 "%s%s attacks %s (%s) with %s → No damage (armor %d)",
                 critText,
                 attackerName,
                 targetName,
                 result.zoneName,
                 weaponName,
                 result.armorProtection
        );
    }

    return result;
}

ShaiaWeapon* shaia_get_equipped_weapon(Entity* entity) {
    if (!entity) return NULL;
    return &entity->selectedWeapon;
}

/* NOTE: unused
static void shaia_heal_actor(Entity* e, uint8_t amount_unused) {
    (void)amount_unused;

    if (e->dead) return;

    for (int i = 0; i < Z_COUNT; ++i) {
        e->zoneCondition[i] = C_UNINJURED;
        e->zoneEffect[i]  = E_OK_SHAIA;
    }

    e->unconscious = false;

    play_sound("heal");
}*/

bool shaia_equip_armor(Entity* e, int armor_index) {
    if (!e) return false;
    if (armor_index < 0 || armor_index >= numArmor) return false;

    if (e->armorCount >= MAX_ARMORS)
        return false;

    // Deep copy into entity-local storage
    e->armor[e->armorCount] = armorParts[armor_index];

    // Pointer to the copy
    e->armor_ptr[e->armorCount] = &e->armor[e->armorCount];

    // Mark ownership (false = not from global table)
    e->owns_armor[e->armorCount] = false;

    e->armorCount++;
    return true;
}

/*
// TODO FUTURE: Create armor with malloc
ShaiaArmorElement* shaia_create_armor(int index) {
    ShaiaArmorElement* a = malloc(sizeof(ShaiaArmorElement));
    *a = armorParts[index];   // copy template
    return a;
}
// Equip armor by storing the pointer
bool shaia_equip_armor(Entity* e, int armor_index) {
    if (e->armorCount >= MAX_ARMORS) return false;

    ShaiaArmorElement* item = shaia_create_armor(armor_index);

    e->armor_ptr[e->armorCount] = item;
    e->owns_armor[e->armorCount] = true;   // entity owns this item
    e->armorCount++;

    return true;
}

Unequip armor by moving the pointer:
ShaiaArmorElement* item = e->armor_ptr[i];
chest->items[chest_slot] = item;
e->armor_ptr[i] = NULL;

Free armor only when no one owns it:
free(item);

How this affects save/load:
You no longer save pointers. You save item data:
armor_index
durability
custom stats
*/



