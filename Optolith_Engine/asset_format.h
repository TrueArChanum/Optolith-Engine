

// asset_format.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>

#define ASSET_MAGIC 0x41535354u  // 'ASST'
#define ASSET_NAME_MAX 256       // WARNING: changing this, will break older .pak Files!

// Compression types
#define COMP_NONE 0
#define COMP_LZ4  1

typedef struct {

    uint32_t magic;
    uint32_t version;
    uint32_t file_count;
    uint32_t index_offset;

} AssetHeader;

typedef struct {

    char     name[ASSET_NAME_MAX];
    uint32_t offset;                 // from start of pak
    uint32_t compressed_size;
    uint32_t original_size;
    uint32_t crc32;
    uint8_t  compression_type;       // COMP_*
    uint8_t  reserved[3];

} AssetEntry;
