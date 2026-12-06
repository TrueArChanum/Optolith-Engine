
//  rules.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "frame_time.h"
#include "rules.h"
#include "xp_system.h"
#include "log.h"
#include "projectile.h"
#include "affiliation.h"
#include "effects.h"
#include "memguard.h"
#include "tile.h"

#define HALBIERE(x)    ((x) >> 1)
#define DOPPELT(x)     ((x) << 1)
#define SAFE_SUB(a,b)  ((a) > (b) ? (a) - (b) : 0)

enum {  MAX_EFFECTIVE_RANGE = 5 };  // NOTE: Viewport is only 13x9 TILEs!

GameState* get_game_state(void);

const Effect effectTable[ST_COUNT][C_COUNT] = {
    // 🪨 ST_TRAUMA
    { E_BLAUER_FLECK, E_PRELLUNG, E_PLATZWUNDE, E_KNOCHENBRUCH, E_ZERSPLITTERT, E_ZERSTOERT },
    // 🪨 ST_TOEDLICH
    { E_PIEKSER, E_STICH, E_DURCHBOHRUNG, E_AUFPIESS, E_PFAEHLUNG, E_VERNICHTUNG },
    // 🪨 ST_SCHNITT
    { E_SCHRAMME, E_SCHNITTWUNDE, E_TIEFER_SCHNITT, E_ZERFETZUNG, E_ZERTEILUNG, E_RUPTUR },
    // 🔥 ST_PLASMA
    { E_SENGEN, E_VERBRENNUNG, E_KAUTERISIERUNG, E_VERKOHUNG, E_VERASCHUNG, E_ATOMISIERUNG }
};

const char* zoneNames[TZ_COUNT] = {
    "Left Foot", "Right Foot", "Left Shin", "Right Shin",
    "Left Thigh", "Right Thigh", "Left Upper Arm", "Right Upper Arm",
    "Left Forearm", "Right Forearm", "Left Hand", "Right Hand",
    "Left Shoulder", "Right Shoulder", "Chest", "Back",
    "Abdomen", "Skull", "Face", "Neck"
};

const char* conditionNames[C_COUNT] = {
    "Uninjured",
    "Scratch", "Injury", "Severe Wound", "Grave Wound", "Mortal Wound", "Fatal Wound"
};

const char* effectNames[] = {
    // 🪨 Solid
    "Bruise", "Contusion", "Gash", "Fracture", "Shattered", "Destroyed",
    "Pinch", "Prickle", "Pierced", "Impaled", "Skewered", "Annihilated",
    "Graze", "Cut", "Deep Cut", "Ripped", "Severed", "Ruptured",
    // 🔥 Plasma
    "Singed", "Burned", "Cauterized", "Charred", "Ashen", "Atomized",

    "OK"
};

static const char* KraftBeschreibung[] = {
    "Guinea Pig", "Toddler", "Waifu", "Loadbearer", "Gladiator", "Titan",
    "Superhuman", "Prime"
};

static const char* GeschwindigkeitBeschreibung[] = {
    "Statue", "Snail", "Turtle", "Marmot", "Sprinter",
    "Ninja", "Panther", "Superhuman", "Omega"
};

static const char* WaffenfertigkeitBeschreibung[] = {
    "Untrained", "Rookie", "Novice", "Adept",
    "Veteran", "Master", "Grandmaster", "Legend"
};

static const char* KonstitutionBeschreibung[] = {
    "Corpse", "Wet Tissue", "Paper-Thin", "Dust Bunny",
    "Soap Bubble", "Soft", "Squishy", "Fragile", "Tender",
    "Tough", "Robust", "Ironclad", "Unyielding", "Bulwark",
    "Titanium", "Juggernaut", "Adamantine", "Zortrium",
    "Orichalcum", "Xentronium", "Raumschiff Enterprise"
};

const char* getKraftBeschreibung(uint8_t value) {
    return KraftBeschreibung[(value > MAX_KRAFT_DESC) ? MAX_KRAFT_DESC : value];
}

const char* getGeschwBeschreibung(uint8_t value) {
    return GeschwindigkeitBeschreibung[(value > MAX_GESCHW_DESC) ? MAX_GESCHW_DESC : value];
}

const char* getWaffenBeschreibung(uint8_t value) {
    return WaffenfertigkeitBeschreibung[(value > MAX_WAFFEN_DESC) ? MAX_WAFFEN_DESC : value];
}

const char* getKonstitutionBeschreibung(uint8_t value) {
    return KonstitutionBeschreibung[(value > MAX_KONSTITUTION_DESC) ? MAX_KONSTITUTION_DESC : value];
}

uint8_t berechneRuestungsschutz(const Kaempfer* ziel, Trefferzone zone, Schadentyp typ) {
    uint8_t summe = 0;
    for (uint8_t i = 0; i < ziel->ruestungAnzahl; ++i) {
        const RuestungsElement* r = &ziel->ruestung[i];
        for (uint8_t j = 0; j < r->zonenAnzahl; ++j) {
            if (r->zonen[j] == zone) {
                switch (typ) {
                    case ST_TRAUMA:  summe += r->trauma;  break;
                    case ST_SCHNITT: summe += r->schnitt; break;
                    case ST_TOEDLICH:summe += r->stich;   break;
                    default:
                        break;
                }
                break;
            }
        }
    }
    return summe;
}

Condition calcCondition(uint16_t effektiverSchaden, uint8_t Konstitution, bool critical) {
    if (critical && effektiverSchaden > DOPPELT(Konstitution))  return C_VER_WUNDE;
    if (effektiverSchaden > DOPPELT(Konstitution))              return C_FAT_WUNDE;
    if (effektiverSchaden > Konstitution)                       return C_KRT_WUNDE;
    if (effektiverSchaden == Konstitution)                      return C_WUNDE;
    if (effektiverSchaden > HALBIERE(Konstitution))             return C_VERLETZUNG;
    return C_KRATZER;
}

Effect getEffect(Schadentyp typ, Condition cond, bool isCritical) {
    // Skip unmapped conditions
    if (cond <= C_UNVERLETZT || cond >= C_COUNT) return E_OK;

    // Map C_KRATZER (1) → index 0, C_VERLETZUNG (2) → index 1, etc.
    uint8_t index = (uint8_t)(cond - 1);

    // Apply critical offset if within bounds
    if (isCritical && index + 1 < MAX_EFFECTS_PER_TYPE) {
        index += 1;
    }

    return effectTable[typ][index];
}

// Name, damageType, bonusDamage, diceType, rangeMin, rangeMax, projectileType, attackSound, Sprite_index
const Waffe waffen[] = {
    { "Fist",     ST_TRAUMA,    1,  4, 1, 1,  "fist",       "fist_punch",  128 },    // 127= empty Inventar Slot, btw.
    { "Fangs",    ST_TRAUMA,    1,  8, 1, 1,  "fangs",      "fangs_bite",  126 },
    { "Katana",   ST_SCHNITT,   8,  8, 1, 1,  "katana",     "slash_sound", 107 },
    { "Spear",    ST_TOEDLICH,  4, 10, 2, 2,  "spear",      "spear_thrust", 74 },
    { "Flail",    ST_TRAUMA,    1, 12, 2, 2,  "flail",      "flail_crack", 102 },
    { "Bow",      ST_TOEDLICH,  5,  6, 3, 4,  "arrow",      "arrow",        45 },
    { "Shuriken", ST_SCHNITT,   4,  4, 2, 3,  "shuriken",   "shuriken",    129 }
};
const int numWaffen = sizeof(waffen) / sizeof(Waffe);

// Name, trauma, schnitt, stich(toedlich), zone, zoneCount, Sprite_index -> TODO New sprites for armour...
const RuestungsElement ruestungsteile[] = {
    { "Padded Arming Cap",  4,  2,  2, {TZ_SCHADEL, TZ_HALSKANAL}, 2, 26 },
    { "Mail Coif",          0, 10,  5, {TZ_SCHADEL, TZ_HALSKANAL}, 2, 28 },
    { "Great Helm",         6, 14,  8, {TZ_SCHADEL, TZ_GESICHT}, 2, 25 },
    { "Manica",             2,  4,  2, {TZ_RECHTER_OBERARM, TZ_RECHTE_SCHULTER}, 2, 30 },
    { "Cuirass",            8, 18, 13, {TZ_BRUST, TZ_RUECKEN, TZ_BAUCH}, 3, 31 },
    { "Hauberk",            0, 16,  9, {TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL, TZ_LINKER_OBERARM, TZ_RECHTER_OBERARM,
                                        TZ_LINKER_UNTERARM, TZ_RECHTER_UNTERARM, TZ_LINKE_HAND, TZ_RECHTE_HAND, TZ_LINKE_SCHULTER,
                                        TZ_RECHTE_SCHULTER, TZ_BRUST, TZ_RUECKEN, TZ_BAUCH}, 13, 27 },
    { "Chausses",           0, 10,  5, {TZ_LINKER_FUSS, TZ_RECHTER_FUSS, TZ_LINKES_SCHIENE, TZ_RECHTES_SCHIENE,
                                        TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL}, 6, 11 },
    { "Gambeson",           8,  4,  4, {TZ_LINKER_OBERSCHENKEL, TZ_RECHTER_OBERSCHENKEL, TZ_LINKER_OBERARM, TZ_RECHTER_OBERARM,
                                        TZ_LINKER_UNTERARM, TZ_RECHTER_UNTERARM, TZ_LINKE_HAND, TZ_RECHTE_HAND, TZ_LINKE_SCHULTER,
                                        TZ_RECHTE_SCHULTER, TZ_BRUST, TZ_RUECKEN, TZ_BAUCH}, 13, 125 }
};
const int numRuestung = sizeof(ruestungsteile) / sizeof(RuestungsElement);

static bool beinUnbrauchbar(const Kaempfer* k, bool links) {
    return (
        k->zonenZustand[links ? TZ_LINKER_FUSS : TZ_RECHTER_FUSS] >= C_VER_WUNDE ||
        k->zonenZustand[links ? TZ_LINKES_SCHIENE : TZ_RECHTES_SCHIENE] >= C_VER_WUNDE ||
        k->zonenZustand[links ? TZ_LINKER_OBERSCHENKEL : TZ_RECHTER_OBERSCHENKEL] >= C_VER_WUNDE
    );
}

bool kannLaufen(const Kaempfer* k) {
    bool linksKaputt = beinUnbrauchbar(k, true);
    bool rechtsKaputt = beinUnbrauchbar(k, false);

    return !(linksKaputt && rechtsKaputt);
}

static bool armUnbrauchbar(const Kaempfer* k, bool links) {
    return (
        k->zonenZustand[links ? TZ_LINKE_HAND : TZ_RECHTE_HAND] >= C_VER_WUNDE ||
        k->zonenZustand[links ? TZ_LINKER_UNTERARM : TZ_RECHTER_UNTERARM] >= C_VER_WUNDE ||
        k->zonenZustand[links ? TZ_LINKER_OBERARM : TZ_RECHTER_OBERARM] >= C_VER_WUNDE
    );
}

bool kannAngreifen(const Kaempfer* k) {
    return !(armUnbrauchbar(k, true) && armUnbrauchbar(k, false));
}

uint32_t get_attack_cooldown_duration(uint8_t geschwindigkeit) {

    static const uint32_t cooldown_durations[] = {
        16000, // geschwindigkeit = 0 → "Statue"
        8000,  // geschwindigkeit = 1 → "Snail"
        4000,  // geschwindigkeit = 2 → "Turtle"
        2000,  // geschwindigkeit = 3 → "Marmot"
        1000,  // geschwindigkeit = 4 → "Fit Human"
        500,   // geschwindigkeit = 5 → "Ninja"
        250,   // geschwindigkeit = 6 → "Bruce Lee"
        125,   // geschwindigkeit = 7 → "Hokuto no Ken"
        62     // geschwindigkeit = 8 → "Superhuman"
    };

    if (geschwindigkeit == 0) return cooldown_durations[0];
    if (geschwindigkeit > 8) return cooldown_durations[8];
    return cooldown_durations[geschwindigkeit];
}

uint32_t get_attack_cooldown_duration_for_kaempfer(const Kaempfer* k) {
    uint8_t geschwindigkeit = k->Geschwindigkeit;
    uint32_t base = get_attack_cooldown_duration(geschwindigkeit);

    if (armUnbrauchbar(k, true)) base += 2000;  // 🕒 Left arm penalty
    if (armUnbrauchbar(k, false)) base += 2000; // 🕒 Right arm penalty

    if (!kannAngreifen(k)) base += 2000;        // 🕒 General attack restriction

    if (k->istBewusstlos) base += 4000;         // 😵 Unconscious penalty

    return base;
}

uint32_t get_spell_cooldown(Kaempfer* k, uint8_t spell_level) {
    uint32_t base = get_attack_cooldown_duration(k->Geschwindigkeit);
    return base * spell_level;
}

void update_kaempfer_cooldown(Kaempfer* k, uint32_t delta_time) {
    // ⏱ Time-based attack cooldown (in ms)
    if (k->attackCooldown > delta_time) {
        k->attackCooldown -= delta_time;
    } else {
        k->attackCooldown = 0;
    }

    // ⏱ Individual Cooldown for Spell Slots (UI feedback or legacy logic)
    for (int i = 0; i < MAX_SPELLS; i++) {
        if (k->spellCooldowns[i] > delta_time) {
            k->spellCooldowns[i] -= delta_time;
        } else {
            k->spellCooldowns[i] = 0;
        }
    }

    // ⏱ Shared Cooldown per Spell Type (prevents AI multicasting same spell)
    for (int i = 0; i < SPELL_COUNT; i++) {
        if (k->sharedSpellCooldowns[i] > delta_time) {
            k->sharedSpellCooldowns[i] -= delta_time;
        } else {
            k->sharedSpellCooldowns[i] = 0;
        }
    }

    // 🧠 Frame-based AI cooldown
    if (k->aiCooldown > 0) k->aiCooldown--;

    // 🧍 Frame-based push cooldown
    if (k->pushCooldown > 0) k->pushCooldown--;
}

bool is_spell_ready(Kaempfer* k, int spell_index) {
    if (spell_index < 0 || spell_index >= MAX_SPELLS) return false;
    return k->spellCooldowns[spell_index] == 0;
}

void update_cooldowns(GameState* state, uint32_t delta_time) {
    update_kaempfer_cooldown(state->player, delta_time);

    for (int i = 0; i < state->enemy_count; i++) {
        if (state->enemies[i].active) {
            update_kaempfer_cooldown(&state->enemies[i], delta_time);
        }
    }

    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (boss->active && boss->unit.kaempfer_ptr) {
            update_kaempfer_cooldown(boss->unit.kaempfer_ptr, delta_time);
        }
    }

    // 🧑‍🤝‍🧑 Update vendors
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;
        update_kaempfer_cooldown(&npc->npc, delta_time);
    }
}

bool is_attack_cooldown_ready(Kaempfer* k) {
    return k->attackCooldown == 0;
}

bool checkBesiegt(Kaempfer* k, bool grant_xp) {
    if (k->istTot) return true;

    char temp_message[256];

    // ☠️ Death by critical zone damage
    for (uint8_t i = 0; i < TZ_COUNT; ++i) {
        Condition c = k->zonenZustand[i];

        if (
            (i == TZ_SCHADEL     && c >= C_FAT_WUNDE) ||
            (i == TZ_HALSKANAL   && c >= C_FAT_WUNDE) ||
            (i == TZ_BRUST       && c >= C_FAT_WUNDE) ||
            (i == TZ_BAUCH       && c >= C_VER_WUNDE)
        ) {
            k->istTot = true;
            snprintf(temp_message, sizeof(temp_message),
                     "%s dies from mortal wound > %s!",
                     k->name ? k->name : "Enemy", zoneNames[i]);
            log_message(temp_message);
            break;
        }

        // 😵 Gesicht – unconscious from trauma
        if (i == TZ_GESICHT && c >= C_VER_WUNDE && !k->istBewusstlos) {
            k->istBewusstlos = true;
            snprintf(temp_message, sizeof(temp_message),
                     "%s collapses from severe face injury!",
                     k->name ? k->name : "Enemy");
            log_message(temp_message);
            return true;
        }
    }

    // 💤 Cumulative trauma → death check
    uint8_t schwereTreffer = 0;
    for (uint8_t i = 0; i < TZ_COUNT; ++i) {
        if (k->zonenZustand[i] >= C_WUNDE) schwereTreffer++;
    }

    if (schwereTreffer >= k->Konstitution && !k->istTot) {
        k->istTot = true;
        snprintf(temp_message, sizeof(temp_message),
                 "%s succumbs to cumulative wounds!",
                 k->name ? k->name : "Enemy");
        log_message(temp_message);
    }

    // 🏆 Victory trigger ONLY if Kraken is slain
    if (k->istTot) {
        GameState* state = get_game_state();
        for (int i = 0; i < state->boss_count; ++i) {
            BossUnit* boss = &state->bosses[i];
            if (boss->kaempfer_ptr == k &&
                k->name &&
                strcmp(k->name, "Kraken") == 0) {
                state->pending_victory = true;
            break;
                }
        }
    }

    // 🧠 XP reward logic
    Kaempfer* killer = k->lastAttacker;

    if (grant_xp && k->istTot && killer && killer != k) {
        GameState* state = get_game_state();
        grant_xp_for_kill(state, killer, k);
    }

    else if (!grant_xp && k->istTot) {
        log_message("Crushed... — no XP awarded.");
    }

    // ☠️ Game over if player is slain
    if (k == get_game_state()->player && k->istTot && !get_game_state()->game_over) {
        log_message("Hero was slain.");
        get_game_state()->game_over = true;
    }

    // 🧹 Clear attacker reference after death
    if (k->istTot) {
        k->lastAttacker = NULL;
        printf("💀 checkBesiegt: name=%s, istTot=%d, kaempfer_ptr=%p\n",
               k->name, k->istTot, (void*)k);
    }

    return k->istTot || k->istBewusstlos;
}

// 🏹 Calculate effective weapon range based on terrain, movement mode, and vision
void get_effective_weapon_range(const Kaempfer* k,
                                TerrainType terrain,
                                int darknessRadius,
                                uint8_t* outMin,
                                uint8_t* outMax)
{
    const Waffe* weapon = get_equipped_weapon((Kaempfer*)k);
    if (!weapon) {
        *outMin = 1;
        *outMax = 1;
        return;
    }

    int minRange = weapon->rangeMin;
    int maxRange = weapon->rangeMax;

    // Only apply modifiers for long-range weapons (maxRange >= 3)
    if (maxRange >= 3 && weapon->diceType != 0) {
        if (k->movementMode == MOVE_MODE_FLYING) {
            // Flying units always get +1/+1
            minRange = (minRange + 1 <= MAX_EFFECTIVE_RANGE) ? minRange + 1 : MAX_EFFECTIVE_RANGE;
            maxRange = (maxRange + 1 <= MAX_EFFECTIVE_RANGE) ? maxRange + 1 : MAX_EFFECTIVE_RANGE;
        } else {
            switch (terrain) {
                case TERRAIN_HILL:
                    minRange = (minRange + 1 <= MAX_EFFECTIVE_RANGE) ? minRange + 1 : MAX_EFFECTIVE_RANGE;
                    maxRange = (maxRange + 1 <= MAX_EFFECTIVE_RANGE) ? maxRange + 1 : MAX_EFFECTIVE_RANGE;
                    break;
                case TERRAIN_FOREST:
                    minRange = (minRange - 1 >= 1) ? minRange - 1 : 1;
                    maxRange = (maxRange - 1 >= 1) ? maxRange - 1 : 1;
                    break;
                default:
                    break;
            }
        }

        // 👁️ Bad vision penalty cause of darkness
        if (darknessRadius > 0 && darknessRadius <= 7.5f) {

            minRange = (minRange - 1 >= 1) ? minRange - 1 : 1;
            maxRange = (maxRange - 1 >= 1) ? maxRange - 1 : 1;
        }
    }

    *outMin = (uint8_t)minRange;
    *outMax = (uint8_t)maxRange;
}

// Land effect
uint8_t get_terrain_defense_multiplier(TerrainType terrain, MovementMode mode) {
    // ✈️ Flying units always ignore terrain
    if (mode == MOVE_MODE_FLYING) return 1;

    switch (terrain) {
        case TERRAIN_FOREST:  return 2;
        case TERRAIN_HILL:    return 3;
        case TERRAIN_WATER:   return (mode == MOVE_MODE_AQUATIC) ? 3 : 1;
        case TERRAIN_DESERT:  return 1; // will be halved manually
        default:              return 1;
    }
}

void apply_default_defense(Kaempfer* k) {
    k->baseDefense = 12;
    if (k->movementMode == MOVE_MODE_FLYING) {
        k->baseDefense = 4;
    }
}

uint8_t calc_effective_defense(const Kaempfer* k) {
    int tx = k->position.x / TILE_SIZE;
    int ty = k->position.y / TILE_SIZE;
    Tile* tile = get_tile(tx, ty);
    TerrainType terrain = tile ? tile->terrain_type : TERRAIN_GRASS;

    uint8_t effectiveDefense = k->baseDefense;

    if (k->movementMode != MOVE_MODE_FLYING) {
        uint8_t multiplier = get_terrain_defense_multiplier(terrain, k->movementMode);
        effectiveDefense *= multiplier;

        if (k->movementMode == MOVE_MODE_AQUATIC && terrain != TERRAIN_WATER) {
            effectiveDefense /= 2;
        }
        if (terrain == TERRAIN_DESERT) {
            effectiveDefense /= 2;
        }
    }
    // ⚡ Dash buff AFTER terrain
    if (k->isDashing && g_frame_time.ticks < k->dash_active_until) {
        effectiveDefense += 25;
        if (effectiveDefense > 100) effectiveDefense = 100;
    }

    return effectiveDefense;
}

AttackResult fuehreAngriffMitErgebnis(Kaempfer* angreifer,
                                      Kaempfer* ziel,
                                      bool gezielt,
                                      Trefferzone manuelleZone,
                                      uint8_t trefferwurf,
                                      Schadentyp schadentyp,
                                      uint8_t diceType,
                                      uint8_t bonusDamage) {
    AttackResult result = {0};
    result.patzer = false;
    result.critical = false;
    result.getroffen = false;

    // 🎯 Critical and Patzer thresholds
    uint8_t critWindow  = angreifer->Waffenfertigkeit;
    uint8_t patzerStart = (critWindow == 0) ? 13 : 20;

    if (gezielt) {
        critWindow  = HALBIERE(critWindow);
        patzerStart = HALBIERE(patzerStart);
        if (patzerStart <= critWindow) patzerStart = critWindow + 1;
    }

    result.critical = (trefferwurf <= critWindow);
    result.patzer   = (trefferwurf >= patzerStart);

    result.zone = gezielt ? manuelleZone : (Trefferzone)(rng_range(&angreifer->rng, TZ_COUNT));

    // 🧱 Terrain-based Defense check
    uint8_t effectiveDefense = calc_effective_defense(ziel);

    // 🎲 Miss check
    uint8_t missRoll = rng_range(&angreifer->rng, 100);
    if (missRoll < effectiveDefense) {
        snprintf(result.statusText, sizeof(result.statusText),
                 "Miss! (%d%% defense)", effectiveDefense);
        return result;
    }

    // 🛡️ Armor or Resistance protection
    if (schadentyp == ST_PLASMA) {
        result.armorProtection = ziel->plasmaResistance;
    } else {
        result.armorProtection = berechneRuestungsschutz(ziel, result.zone, schadentyp);
    }

    // 🎲 Damage roll
    uint8_t diceCount = HALBIERE(angreifer->Kraft);
    if (diceCount == 0) diceCount = 1;
    if (diceType == 0) diceType = 1;

    result.bonusDamage = bonusDamage;
    result.baseDamage = 0;
    for (uint8_t i = 0; i < diceCount; ++i)
        result.baseDamage += rng_range(&angreifer->rng, diceType) + 1;

    // 💪 Power-based reduction
    if (angreifer->Kraft == 0) {
        result.baseDamage = 0;
    } else if (angreifer->Kraft == 1) {
        result.baseDamage /= 2;
    } else if (angreifer->Kraft % 2 == 0 && angreifer->Kraft >= 2) {
        result.baseDamage = SAFE_SUB(result.baseDamage, 1);
    }

    // 🧮 Final damage
    uint16_t rawDamage = result.baseDamage + result.bonusDamage;
    result.effectiveDamage = SAFE_SUB(rawDamage, result.armorProtection);

    // 🩸 Apply wound if damage penetrates
    if (result.effectiveDamage > 0) {
        result.condition = calcCondition(result.effectiveDamage, ziel->Konstitution, result.critical);
        apply_wound(ziel, result.zone, result.condition, schadentyp, result.critical);

        result.condition = ziel->zonenZustand[result.zone];
        result.effect = ziel->zonenEffekt[result.zone];
        result.getroffen = true;

        ziel->lastAttacker = angreifer;

        if (result.getroffen && angreifer && ziel) {
            adjust_affiliation(ziel, angreifer->species, -1);
//            SDL_Log("⚠️ %s now more hostile to %s's species (%d → %d)",
//                    ziel->name,
//                    angreifer->name,
//                    ziel->affiliations[angreifer->species] + 1,  // previous value
//                    ziel->affiliations[angreifer->species]);     // new value
//                    ziel->personallyHostileTo[angreifer->id] = true;
        }
    }

    // 🧾 Status text
    snprintf(result.zoneName, sizeof(result.zoneName), "%s", zoneNames[result.zone]);

    if (result.getroffen) {
        snprintf(result.conditionName, sizeof(result.conditionName), "%s", conditionNames[result.condition]);
        snprintf(result.effectName, sizeof(result.effectName), "%s", effectNames[result.effect]);
        snprintf(result.statusText, sizeof(result.statusText),
                 "%s hits %s > %s (%s)",
                 result.critical ? "Critical" : ">",
                 result.zoneName,
                 result.effectName,
                 result.conditionName);
    } else {

        if (schadentyp == ST_PLASMA) {
            snprintf(result.statusText, sizeof(result.statusText),
                     "No damage to %s ...absorbed by %d plasma resistance!",
                     result.zoneName,
                     result.armorProtection);
        } else {
            snprintf(result.statusText, sizeof(result.statusText),
                     "No damage to %s ...blocked by %d armor!",
                     result.zoneName,
                     result.armorProtection);
        }
    }

    return result;
}

Kaempfer* get_actor_at_tile(GameState* state, int tx, int ty) {
    // 👑 Check Hero
    if (state->player && !is_poisoned_ptr(state->player)) {
        int hx = state->player->position.x / TILE_SIZE;
        int hy = state->player->position.y / TILE_SIZE;
        if (hx == tx && hy == ty && !state->player->istTot) return state->player;
    }

    // 🔍 Check enemies
    for (int i = 0; i < MAX_ENEMIES; i++) {
        Unit* unit = &state->enemy_units[i];
        if (!unit || is_poisoned_ptr(unit)) continue;

        Kaempfer* k = unit->kaempfer_ptr;
        if (!k || is_poisoned_ptr(k) || !k->active || k->istTot) continue;

        if (!unit->movement || is_poisoned_ptr(unit->movement)) continue;

        int ex = unit->movement->logical_x;
        int ey = unit->movement->logical_y;

        if (ex == tx && ey == ty) return k;
    }

    // 🐙 Check bosses
    for (int i = 0; i < state->boss_count; i++) {
        BossUnit* boss = &state->bosses[i];
        if (!boss || is_poisoned_ptr(boss)) continue;

        Kaempfer* k = boss->kaempfer_ptr;
        if (!k || is_poisoned_ptr(k) || !boss->active || k->istTot) continue;

        Unit* unit = &boss->unit;
        if (!unit->movement || is_poisoned_ptr(unit->movement)) continue;

        int bx = unit->movement->logical_x;
        int by = unit->movement->logical_y;

        if (bx == tx && by == ty) return k;
    }

    // 🧍 Check interactables
    for (int i = 0; i < MAX_INTERACTABLES; i++) {
        InteractableNPC* npc = &state->interactables[i];
        if (!npc || is_poisoned_ptr(npc) || !npc->active) continue;

        Kaempfer* k = &npc->npc;
        if (!k || is_poisoned_ptr(k) || !k->active || k->istTot) continue;

        int ix = k->position.x / TILE_SIZE;
        int iy = k->position.y / TILE_SIZE;

        if (ix == tx && iy == ty) return k;
    }

    return NULL;
}

bool handle_combat_action(GameState* state, int px, int py, Direction facing, MenuOption selected) {

    Kaempfer* player = state->player;

    // 🚫 Prevent fallback to ATTACK if spell targeting failed
    if (state->targeting_mode == TARGETING_SPELL) {
        bool is_spell_selected = selected >= SPELL_SLOT_1 && selected <= SPELL_SLOT_4;
        bool has_effect = state->selected_spell_effect != NULL;

        if (!is_spell_selected || !has_effect) {
            printf("Spell targeting aborted — invalid selection or missing effect.");
            trigger_error_feedback(state, "Spell targeting failed.");
            state->combat_selected_action = MENU_NONE;
            state->targeting_mode = TARGETING_NONE;
            return true;
        }

        if (state->targeting_mode != TARGETING_SPELL) {
            trigger_error_feedback(state, "Spell targeting aborted — wrong mode.");
            return true;
        }
    }

    uint8_t count = state->enemy_count;

    Kaempfer* target_kaempfer = NULL;
    Unit* target_unit = NULL;

    if (state->selected_target_is_vendor) {
        if (state->selected_target_index >= MAX_INTERACTABLES) return true;
        InteractableNPC* npc = &state->interactables[state->selected_target_index];
        if (!npc->active || npc->type != INTERACTABLE_VENDOR) return true;

        target_kaempfer = &npc->npc;
        target_unit = &npc->unit;
    }
    else if (state->selected_target_is_boss) {
        if (state->selected_target_index >= state->boss_count) return true;
        BossUnit* boss = &state->bosses[state->selected_target_index];
        if (!boss->active || !boss->unit.movement || !boss->unit.kaempfer_ptr || boss->unit.kaempfer_ptr->istTot) return true;

        target_kaempfer = boss->unit.kaempfer_ptr;
        target_unit = &boss->unit;
    }
    else {
        if (state->selected_target_index >= state->enemy_count) return true;
        Unit* unit = &state->enemy_units[state->selected_target_index];
        Kaempfer* enemy = &state->enemies[state->selected_target_index];
        if (enemy->istTot || !unit->movement || !unit->kaempfer_ptr) return true;

        target_kaempfer = enemy;
        target_unit = unit;
    }

    // 🔮 Spell logic
    if (selected >= SPELL_SLOT_1 && selected < SPELL_SLOT_1 + SPELL_COUNT) {
        int spell_index = selected - SPELL_SLOT_1;

        // ⏳ Check cooldown
        if (!is_spell_ready(player, spell_index)) {
            trigger_error_feedback(state, "Spell on cooldown!");
            return true;
        }

        // 🧙 Execute spell effect
        if (state->selected_spell_effect) {
            Spell* spell = &state->spells[spell_index];
            int tx = target_unit->movement->logical_x;
            int ty = target_unit->movement->logical_y;

            bool success = state->selected_spell_effect(state, player, spell->level, tx, ty);

            state->lastErrorText[0] = '\0';
            return success;
        }

        state->combat_selected_action = MENU_NONE;
        state->targeting_mode = TARGETING_NONE;
    }

        switch (selected) {
                case ATTACK: {
                    if (!target_kaempfer || !target_unit || target_kaempfer->istTot || !target_unit->movement) {
                        strncpy(state->statusNotification, "No valid target!", sizeof(state->statusNotification));
                        play_sound("error");
                        return true;
                    }

                    uint8_t wurf = rng_range(&player->rng, 20) + 1;

                    Waffe* waffe = get_equipped_weapon(player);
                    AttackResult res = fuehreAngriffMitErgebnis(player, target_kaempfer, false, TZ_BRUST, wurf,
                                                                waffe->typ, waffe->diceType, waffe->bonusSchaden);

                    log_message(res.statusText);

                    if (waffe) {
                        create_projectile(player, &state->player_unit, target_kaempfer, target_unit);
                    }

                    if (!res.getroffen) {
                        // 🛡️ Miss due to terrain-based Defence
                        push_flash(
                            target_unit->movement->render_x,
                            target_unit->movement->render_y,
                            "miss!", 10
                        );
                        play_sound("miss"); // Optional: soft sound or silence
                        player->attackCooldown = get_attack_cooldown_duration_for_kaempfer(player);
                        state->lastErrorText[0] = '\0';
                        return true;
                    }

                    checkBesiegt(target_kaempfer, true);

                    target_unit->flash_timer = res.critical ? 14 : 6;

                    push_flash(
                        target_unit->movement->render_x,
                        target_unit->movement->render_y,
                        res.critical ? "!!!" : "*",
                        res.critical ? 14 : 6
                    );

                    play_sound(res.critical ? "crit" : "hit");

                    player->attackCooldown = get_attack_cooldown_duration_for_kaempfer(player);
                    state->lastErrorText[0] = '\0';
                    return true;
                }
                case SNIPE: {
                    if (state->menu_state == TARGETING) {
                        Waffe* weapon = get_equipped_weapon(player);
                        if (!weapon) return true;

                        int tx = px / TILE_SIZE;
                        int ty = py / TILE_SIZE;

                        for (int r = weapon->rangeMin; r <= weapon->rangeMax; r++) {
                            int target_x = tx;
                            int target_y = ty;

                            switch (facing) {
                                case UP:         target_y -= r; break;
                                case DOWN:       target_y += r; break;
                                case LEFT:       target_x -= r; break;
                                case RIGHT:      target_x += r; break;
                                case UP_LEFT:    target_x -= r; target_y -= r; break;
                                case UP_RIGHT:   target_x += r; target_y -= r; break;
                                case DOWN_LEFT:  target_x -= r; target_y += r; break;
                                case DOWN_RIGHT: target_x += r; target_y += r; break;
                                default: break;
                            }

                            for (uint8_t i = 0; i < count; i++) {
                                if (state->enemies[i].istTot || !state->enemy_units[i].movement) continue;

                                int ex = state->enemy_units[i].movement->logical_x;
                                int ey = state->enemy_units[i].movement->logical_y;

                                if (ex == target_x && ey == target_y) {
                                    state->selected_target_index = i;
                                    state->selected_target_is_boss = false;
                                    state->menu_state = ZONE_SELECTING;
                                    reset_zone_input_digits();

                                    state->enemy_units[i].flash_timer = 8;
                                    push_flash(state->enemy_units[i].movement->render_x,
                                               state->enemy_units[i].movement->render_y,
                                               "*", 8);
                                    play_sound("nav");
                                    return false;
                                }
                            }

                            for (uint8_t i = 0; i < state->boss_count; i++) {
                                BossUnit* boss = &state->bosses[i];
                                if (!boss->active || !boss->unit.movement || !boss->unit.kaempfer_ptr || boss->unit.kaempfer_ptr->istTot) continue;

                                int bx = boss->unit.movement->logical_x;
                                int by = boss->unit.movement->logical_y;

                                if (bx == target_x && by == target_y) {
                                    state->selected_target_index = i;
                                    state->selected_target_is_boss = true;
                                    state->menu_state = ZONE_SELECTING;
                                    reset_zone_input_digits();

                                    boss->unit.flash_timer = 8;
                                    push_flash(boss->unit.movement->render_x,
                                               boss->unit.movement->render_y,
                                               "*", 8);
                                    play_sound("nav");
                                    return false;
                                }
                            }

                            for (uint8_t i = 0; i < MAX_INTERACTABLES; i++) {
                                InteractableNPC* npc = &state->interactables[i];
                                if (!npc->active || npc->type != INTERACTABLE_VENDOR) continue;

                                Kaempfer* vendor = &npc->npc;
                                Unit* vendor_unit = &npc->unit;

                                if (!vendor_unit->movement || vendor->istTot) continue;

                                int vx = vendor_unit->movement->logical_x;
                                int vy = vendor_unit->movement->logical_y;

                                if (vx == target_x && vy == target_y) {
                                    state->selected_target_index = i;
                                    state->selected_target_is_boss = false;
                                    state->selected_target_is_vendor = true;  // ✅ Track vendor target
                                    state->menu_state = ZONE_SELECTING;
                                    reset_zone_input_digits();

                                    vendor_unit->flash_timer = 8;
                                    push_flash(vendor_unit->movement->render_x,
                                               vendor_unit->movement->render_y,
                                               "*", 8);
                                    play_sound("nav");
                                    return false;
                                }
                            }
                        }

                        player->attackCooldown = get_attack_cooldown_duration_for_kaempfer(player);
                        state->lastErrorText[0] = '\0';
                        log_message("No target hit!");
                        play_sound("error");
                        return true;
                    }

                    if (state->menu_state == ZONE_SELECTING) {
                        if (!target_kaempfer || !target_unit || target_kaempfer->istTot || !target_unit->movement) {
                            log_message("Invalid target for SNIPE.");
                            return true;
                        }

                        Trefferzone zone = (Trefferzone)state->zone_selected;
                        uint8_t wurf = rng_range(&player->rng, 20) + 1;

                        Waffe* waffe = get_equipped_weapon(player);
                        AttackResult res = fuehreAngriffMitErgebnis(player, target_kaempfer, true, zone, wurf,
                                                                    waffe->typ, waffe->diceType, waffe->bonusSchaden);

                        log_message(res.statusText);

                        if (waffe) {
                            create_projectile(player, &state->player_unit, target_kaempfer, target_unit);
                        }

                        if (!res.getroffen) {
                            push_flash(target_unit->movement->render_x,
                                       target_unit->movement->render_y,
                                       "miss!", 10);
                            play_sound("miss");
                            player->attackCooldown = get_attack_cooldown_duration_for_kaempfer(player);
                            state->lastErrorText[0] = '\0';
                            return true;
                        }

                        checkBesiegt(target_kaempfer, true);

                        target_unit->flash_timer = res.critical ? 14 : 6;
                        push_flash(target_unit->movement->render_x,
                                   target_unit->movement->render_y,
                                   res.critical ? "!!!" : "*",
                                   res.critical ? 14 : 6);
                        play_sound(res.critical ? "crit" : "hit");

                        player->attackCooldown = get_attack_cooldown_duration_for_kaempfer(player);
                        state->lastErrorText[0] = '\0';
                        return true;
                    }

                    return true;
                }

                default:
                    printf("Unhandled combat action: %d", selected);
                    return true;
            }
}

Waffe* get_equipped_weapon(Kaempfer* fighter) {
    if (!fighter) return NULL;
    return &fighter->waehlteWaffe;
}

void heal_actor(Kaempfer* k, uint8_t amount_unused) {
    (void)amount_unused;

    if (k->istTot) return;

    // Fully heal: no wounds, no lingering effects
    for (int i = 0; i < TZ_COUNT; ++i) {
        k->zonenZustand[i] = C_UNVERLETZT;
        k->zonenEffekt[i]  = E_OK;
    }

    k->istBewusstlos = false;

    play_sound("heal");
}

int condition_severity(Condition c) {
    switch (c) {
        case C_KRATZER:   return 1;
        case C_VERLETZUNG:return 2;
        case C_WUNDE:     return 3;
        case C_KRT_WUNDE: return 4;
        case C_FAT_WUNDE: return 5;
        case C_VER_WUNDE: return 6;
        default:          return 0; // C_OK or unknown
    }
}

/* //NOTE:
Normal hit to a zone with same-level wound → ❌ no change.
Critical hit to a zone with same-level wound → ✅ escalate by one level.
Critical hit to a zone with lower-level wound → ✅ escalate to calculated level or +1, whichever is higher.
*/
Condition escalateCondition(Condition current) {
    if (current < C_VER_WUNDE) {
        return (Condition)(current + 1);
    }
    return current; // already max
}

void apply_wound(Kaempfer* k, Trefferzone zone, Condition new_cond, Schadentyp typ, bool critical) {
    Condition current = k->zonenZustand[zone];

    if (current == C_UNVERLETZT || new_cond > current) {
        // 🩸 Apply new or stronger wound
        Effect new_eff = getEffect(typ, new_cond, false);
        k->zonenZustand[zone] = new_cond;
        k->zonenEffekt[zone] = new_eff;
        //log_message("Wound applied or escalated.");
    } else if (critical && new_cond <= current) {
        // ⚠️ Escalate existing wound due to critical hit
        Condition escalated = escalateCondition(current);
        Effect escalated_eff = getEffect(typ, escalated, false);
        k->zonenZustand[zone] = escalated;
        k->zonenEffekt[zone] = escalated_eff;
        log_message("Critical hit escalated existing wound.");
    } else {
        // 🛡️ No change
        log_message("Hit had no effect on existing wound.");
    }
}

// NOTE 🧬 For regeneration or targeted zone heals.
void heal_zone(Kaempfer* k, Trefferzone zone) {
    Condition current = k->zonenZustand[zone];

    // Only heal if there's an actual wound
    if (current > C_UNVERLETZT && current <= C_VER_WUNDE) {
        Condition healed_to = (Condition)(current - 1);

        // Safety check: ensure healed_to is valid
        if (condition_severity(healed_to) >= 0 && healed_to <= C_VER_WUNDE) {
            k->zonenZustand[zone] = healed_to;

            if (healed_to == C_UNVERLETZT) {
                k->zonenEffekt[zone] = E_OK;
            } else {
                k->zonenEffekt[zone] = getEffect(k->schadentyp, healed_to, false);
            }

            //log_message("Zone healed one step.");
        } else {
            log_message("Invalid healing condition during regeneration.");
        }
    } else {
        log_message("Zone is already fully healed or not eligible.");
    }
}

// prevent natural healing for Fatal Wounds
bool is_fatal_wound(Condition cond) {
    return cond >= C_VER_WUNDE;
}
// NOTE 🧬 Called via tick_regeneration(get_player(), delta_time); in game_loop
void tick_regeneration(Kaempfer* k, Uint32 delta_time_ms) {
    if (k->Konstitution == 0) return; // Prevent div by zero

    k->regenerationTimer += delta_time_ms;
    Uint32 interval = 128000 / k->Konstitution; // Regeneration interval in ms

    if (k->regenerationTimer >= interval) {
        k->regenerationTimer = 0;

        // Collect zones with healable wounds (exclude fatal ones)
        int woundedZones[TZ_COUNT];
        int count = 0;

        for (int i = 0; i < TZ_COUNT; ++i) {
            Condition cond = k->zonenZustand[i];
            if (cond > C_UNVERLETZT && !is_fatal_wound(cond)) { // Only healable wounds
                woundedZones[count++] = i;
            }
        }

        if (count > 0) {

            int index = rng_range(&k->rng, count);

            heal_zone(k, woundedZones[index]);
            //log_message("Regeneration eased one wound.");
        } else {
            // No healable wounds found
            // Optional: log_message("Regeneration ticked, but no healable wounds found.");
        }
    }
}

void equip_manica(Kaempfer* k) {
    for (int i = 0; i < numRuestung; i++) {
        if (strcmp(ruestungsteile[i].name, "Manica") == 0) {

            if (k->ruestungAnzahl >= MAX_RUESTUNGEN)
                return;

            // Copy into the by-value array
            k->ruestung[k->ruestungAnzahl] = ruestungsteile[i];

            // Keep pointer array in sync (optional but nice)
            k->ruestung_ptr[k->ruestungAnzahl] = &k->ruestung[k->ruestungAnzahl];
            k->owns_ruestung[k->ruestungAnzahl] = false;

            k->ruestungAnzahl++;
            return;
        }
    }
}

