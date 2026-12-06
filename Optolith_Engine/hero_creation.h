
// hero_creation.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef HERO_CREATION_H
#define HERO_CREATION_H

#include "rules.h"

extern char custom_name[MAX_NAME_LEN];
extern int selected_species;
extern int selected_class;
extern int selected_gender_index;

Kaempfer* create_custom_hero(void);

void apply_species_bonus(Kaempfer* k);
void apply_gender_bonus(Kaempfer* k);
Gender get_gender_type(int species, int gender_index);
int get_gender_count_for_species(int species);
const char* get_gender_name(int species, int gender_index);
void apply_class_bonus(Kaempfer* k);
const char* get_species_name(int species);

#endif
