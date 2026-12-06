
//  affiliation.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include "affiliation_types.h"  // ✅ For AffiliationMatrix
#include "rules.h"              // For Kaempfer

// 🔧 Core API
void init_affiliation_matrix(AffiliationMatrix matrix, Species self_species);
bool is_hostile_to(const Kaempfer* self, const Kaempfer* other);
bool is_friendly_to(const Kaempfer* self, const Kaempfer* other);
int get_affiliation_score(const Kaempfer* self, Species target);
void adjust_affiliation(Kaempfer* self, Species target, int delta);
void apply_alignment_bias(AffiliationMatrix matrix, Alignment alignment);
