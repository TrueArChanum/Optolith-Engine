
// asset_utils.h

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#pragma once

#include <stdint.h>
#include <stddef.h>

uint32_t calculate_crc32(const uint8_t *data, size_t len);
uint8_t *compress_lz4(const uint8_t *src, uint32_t src_size, uint32_t *out_size);
int      decompress_lz4(const uint8_t *src, uint32_t comp_size,
                        uint8_t *dst, uint32_t dst_size);
