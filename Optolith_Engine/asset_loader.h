
// asset_loader.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>
#include "asset_format.h"

#ifdef __cplusplus
extern "C" {
    #endif

    typedef struct AssetPack AssetPack;

    // Unified API for all platforms
    AssetPack *asset_pack_open(const char *path);
    void       asset_pack_close(AssetPack *pack);
    const AssetEntry *asset_find(const AssetPack *pack, const char *name);
    uint8_t   *asset_load(const AssetPack *pack, const char *name, uint32_t *out_size);

    #ifdef __cplusplus
}
#endif


