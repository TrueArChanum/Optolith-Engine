
// hero_creation.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "hero_creation.h"
//#include "SDL.h"
#include "log.h"
#include <string.h>
#include <stdlib.h>

#define DEFAULT_NAME "Hero"

char custom_name[MAX_NAME_LEN] = DEFAULT_NAME;

// TODO: Replace static initializer with proper string copy.
// Currently using: char custom_name[MAX_NAME_LEN] = DEFAULT_NAME;
// This may cause undefined behavior — switch to strncpy(DEFAULT_NAME) or manual assignment.
// NOTE: custom_name is a mutable buffer — must strdup() before assigning to Kaempfer.name
// to ensure safe heap allocation and avoid freeing static memory.

int selected_gender_index = 0;  // used in starting_menu.c
int selected_species = SPECIES_HUMAN;
int selected_class = CLASS_INFILTRATOR;

/* NOTE: unused
static int text_input_active = 0;

static void start_text_input_mode(void) {
    if (!text_input_active) {
        SDL_StartTextInput();
        text_input_active = 1;
    }
}

static void stop_text_input_mode(void) {
    if (text_input_active) {
        SDL_StopTextInput();
        text_input_active = 0;
    }
}

static void handle_text_input(SDL_Event* event) {
    if (event->type != SDL_TEXTINPUT) return;

    char* input = event->text.text;
    size_t input_len = strlen(input);
    size_t cur_len = strlen(custom_name);

    if (cur_len + input_len < MAX_NAME_LEN) {
        strncat(custom_name, input, MAX_NAME_LEN - cur_len - 1);
        play_sound("type");
    }
}

static void handle_backspace(SDL_Event* event) {
    if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_BACKSPACE) {
        size_t len = strlen(custom_name);
        if (len > 0) {
            custom_name[len - 1] = '\0';
            play_sound("erase");
        }
    }
}

static void handle_species_class_toggle(SDL_Event* event, int selected_index) {
    if (event->type != SDL_KEYDOWN) return;

    SDL_Keycode key = event->key.keysym.sym;
    int dir = 0;

    if (key == SDLK_w || key == SDLK_h) {
        dir = -1;
    } else if (key == SDLK_d || key == SDLK_l) {
        dir = 1;
    }

    if (dir != 0) {
        if (selected_index == 1) {
            selected_species = (selected_species + dir + 3) % 3;
            play_sound("nav");
        } else if (selected_index == 2) {
            selected_class = (selected_class + dir + 4) % 4;
            play_sound("nav");
        }
    }
}
*/

Gender get_gender_type(int species, int gender_index) {
    static const Gender mystic_gender_map[] = {
        GENDER_PRIMORDIAL,
        GENDER_UNDEFINED,
        GENDER_TRANSGENDER
    };

    switch (species) {
        case SPECIES_HUMAN:
            return (gender_index == 0) ? GENDER_MALE : GENDER_FEMALE;
        case SPECIES_ROBOT:
            return (Gender)(GENDER_BINARY + gender_index); // Safe linear mapping
        case SPECIES_MYSTIC:
            if (gender_index >= 0 && gender_index < 3)
                return mystic_gender_map[gender_index];
        break;
    }
    return GENDER_UNKNOWN;
}

void apply_species_bonus(Kaempfer* k) {
    if (k->species_bonus_applied) return;

    k->movementMode = MOVE_MODE_DEFAULT;

    switch (selected_species) {
        case SPECIES_HUMAN:
            k->Kraft++;
            k->Geschwindigkeit++;
            k->Konstitution += 7;

            k->isCaster = true;
            k->maxSpellLevel = 1;
            break;

        case SPECIES_MYSTIC: {
            k->Geschwindigkeit++;
            k->Waffenfertigkeit += 2;
            k->Konstitution += 6;

            k->isCaster = true;
            k->maxSpellLevel = 3;

            Gender gender = get_gender_type(SPECIES_MYSTIC, selected_gender_index);

            if (gender == GENDER_TRANSGENDER) {
                k->maxSpellLevel = 4;
            }

            if (gender == GENDER_UNDEFINED) {
                k->movementMode = MOVE_MODE_AQUATIC;
                k->canCrawlOnLand = true;
                if (!k->is_preview)
                    log_message("Meermaid movement mode set to AQUATIC with land-crawling enabled.");
            }
            else if (gender == GENDER_PRIMORDIAL) {
                k->movementMode = MOVE_MODE_FLYING;
                if (!k->is_preview)
                    log_message("Pegasus movement mode set to FLYING.");
            }
            break;
        }

        case SPECIES_ROBOT:
            k->Kraft++;
            k->Konstitution += 8;

            k->isCaster = false;
            k->maxSpellLevel = 0;
            break;

        default:
            break;
    }

    k->species_bonus_applied = true;
}

void apply_gender_bonus(Kaempfer* k) {
    Gender gender_type = get_gender_type(selected_species, selected_gender_index);

    switch (gender_type) {
        case GENDER_MALE:          k->Kraft                         += 1; break;
        case GENDER_FEMALE:        k->Geschwindigkeit               += 1; break;
        case GENDER_BINARY:        k->Kraft                         += 1; break;
        case GENDER_TERNARY:       k->Konstitution                  += 1; break;
        case GENDER_QUANTUM:       k->Waffenfertigkeit              += 2; break;
        case GENDER_PRIMORDIAL:    k->Kraft                         += 1; k->Konstitution   -= 1; break;
        case GENDER_UNDEFINED:     k->Geschwindigkeit               += 1; break;
        case GENDER_TRANSGENDER:   k->Konstitution                  += 1; break; // NOTE: and +1 max spell level!
        default:
            printf("⚠️ Gender bonus skipped — unknown gender_type %u\n", gender_type);
            break;
    }
}

int get_gender_count_for_species(int species) {
    switch (species) {
        case SPECIES_HUMAN:  return 2;
        case SPECIES_ROBOT:  return 3;
        case SPECIES_MYSTIC: return 3;
        default:             return 1;
    }
}

const char* get_gender_name(int species, int gender_index) {
    static const char* human_genders[]  = {"Male", "Female"};
    static const char* robot_genders[]  = {"Binary", "Ternary", "Quantum"};
    static const char* mystic_genders[] = {"Primordial", "Undefined", "Transgender"};

    switch (species) {
        case SPECIES_HUMAN:
            if (gender_index < 2) return human_genders[gender_index];
            break;
        case SPECIES_ROBOT:
            if (gender_index < 3) return robot_genders[gender_index];
            break;
        case SPECIES_MYSTIC:
            if (gender_index < 3) return mystic_genders[gender_index];
            break;
    }
    return "???";
}

void apply_class_bonus(Kaempfer* k) {
    switch (selected_class) {
        case CLASS_INFILTRATOR: k->Geschwindigkeit  += 2; break;
        case CLASS_BRUTE:       k->Kraft            += 2; break;
        case CLASS_STRIKER:     k->Waffenfertigkeit += 2; break;
        case CLASS_ZOMBIE:      k->Konstitution     += 2; break;
        default: break;
    }
}

const char* get_species_name(int species) {
    switch (species) {
        case SPECIES_HUMAN:  return "Human";
        case SPECIES_MYSTIC: return "Mystic";
        case SPECIES_ROBOT:  return "Robot";

        default: return "Unknown";
    }
}

Kaempfer* create_custom_hero(void) {
    Kaempfer* k = calloc(1, sizeof(Kaempfer));  // NOTE: e.g. plasmaResistance defaults to 0 via calloc.
    if (!k) return NULL;

    k->owns_self = true;  // ✅ So free_kaempfer() will free the struct

    if (strlen(custom_name) == 0) {
        strncpy(custom_name, DEFAULT_NAME, MAX_NAME_LEN - 1);
        custom_name[MAX_NAME_LEN - 1] = '\0';
    }

    k->name = strdup(custom_name);  // ✅ dynamically allocated
    k->owns_name = true;

    k->Kraft = 1;
    k->Geschwindigkeit = 1;
    k->Waffenfertigkeit = 1;
    k->Konstitution = 1;
    k->level = 1;
    k->xp = 0; // kinda obsolete...

    k->species = selected_species;
    k->gender = get_gender_type(selected_species, selected_gender_index);
    k->hero_class = selected_class;

    k->species_bonus_applied = false;
    apply_species_bonus(k);
    apply_gender_bonus(k);
    apply_class_bonus(k);

    apply_default_defense(k);  // 🛡️ Terrain-aware Defense

    if (k->isCaster) {
        char msg[64];
        snprintf(msg, sizeof(msg), "Max spell level: %d", k->maxSpellLevel);
        log_message(msg);
    } else {
        char msg[64];
        snprintf(msg, sizeof(msg), "%s cannot cast spells.", get_species_name(k->species));
        log_message(msg);
    }

    log_message("Hero Created!");
    return k;
}
