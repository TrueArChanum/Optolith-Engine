
//  shop_data.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef SHOP_DATA_H
#define SHOP_DATA_H

#include "item.h"

extern Item* potion_items[];    //NOTE: for test spawn chest

// 🔹 Initializes all vendor inventories
void init_vendor_shop_inventory(void);

// 🧑‍🔧 Weapon Vendor (Bourbon)
Item** get_weapon_inventory(void);
int get_weapon_inventory_count(void);

// 🛡️ Armour Vendor (Franz)
Item** get_armour_inventory(void);
int get_armour_inventory_count(void);

// 🧪 Alchemist Vendor (Priscilla)
Item** get_potion_inventory(void);
int get_potion_inventory_count(void);

void reset_vendor_shop_inventory(void);

#endif // SHOP_DATA_H

