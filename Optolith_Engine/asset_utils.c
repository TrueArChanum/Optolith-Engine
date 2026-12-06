
// asset_utils.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#include "asset_utils.h"
#include <stdlib.h>
#include "thirdparty/lz4/lz4.h"

uint32_t calculate_crc32(const uint8_t *data, size_t len) {

    uint32_t crc = 0xFFFFFFFFu;

    for (size_t i = 0; i < len; ++i) {

        crc ^= data[i];

        for (int j = 0; j < 8; ++j)

            crc = (crc >> 1) ^ (0xEDB88320u * (crc & 1u));
    }
    return ~crc;
}

uint8_t *compress_lz4(const uint8_t *src, uint32_t src_size, uint32_t *out_size) {

    int bound = LZ4_compressBound(src_size);
    uint8_t *tmp = malloc(bound);

    if (!tmp) return NULL;

    int res = LZ4_compress_default((const char*)src, (char*)tmp, src_size, bound);

    if (res <= 0) {
        free(tmp);
        return NULL;
    }

    *out_size = (uint32_t)res;
    uint8_t *exact = realloc(tmp, res);

    return exact ? exact : tmp;
}

int decompress_lz4(const uint8_t *src, uint32_t comp_size,

                   uint8_t *dst, uint32_t dst_size) {

    return LZ4_decompress_safe((const char*)src, (char*)dst, comp_size, dst_size);

}

