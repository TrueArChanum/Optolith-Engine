
// damage_types.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

typedef enum Schadentyp {
    // 🪨 Solid   (Trauma, Toedlich, Schnitt)
    ST_TRAUMA = 0,          // Blunt force
    ST_TOEDLICH,            // Lethal piercing/stabbing
    ST_SCHNITT,             // Cutting/slashing
    // 🧊 Fluid   (Acid?)
    //ST_FLUID,
    // 🎈 Gas     (Poison Cloud? Carbon Dioxide Smoke?)
    //ST_GAS,
    // 🔥 Plasma  (Fire, Lightning, High-energy Effects)
    ST_PLASMA,
    ST_COUNT
} Schadentyp;
