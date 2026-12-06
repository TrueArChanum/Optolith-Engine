
// asset_loader.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifndef _WIN32

#include "asset_loader.h"
#include "asset_utils.h"
#include "asset_format.h"

#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>

struct AssetPack {

    AssetHeader header;
    AssetEntry *entries;   // points into mmap
    void       *mmap_data;
    size_t      mmap_size;

};

AssetPack *asset_pack_open(const char *path) {

    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;

    struct stat st;

    if (fstat(fd, &st) != 0) {
        close(fd);
        return NULL;
    }

    if (st.st_size < (off_t)sizeof(AssetHeader)) {
        close(fd);
        return NULL;
    }

    void *map = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);

    close(fd);

    if (map == MAP_FAILED) return NULL;

    AssetPack *pack = calloc(1, sizeof(AssetPack));

    if (!pack) {
        munmap(map, st.st_size);
        return NULL;
    }

    pack->mmap_data = map;
    pack->mmap_size = (size_t)st.st_size;

    memcpy(&pack->header, map, sizeof(AssetHeader));

    if (pack->header.magic != ASSET_MAGIC || pack->header.version != 1) {
        munmap(map, st.st_size);
        free(pack);
        return NULL;
    }

    size_t index_bytes = (size_t)pack->header.file_count * sizeof(AssetEntry);

    if (pack->header.index_offset > pack->mmap_size ||

        pack->header.index_offset + index_bytes > pack->mmap_size) {
        munmap(map, st.st_size);

    free(pack);

    return NULL;
        }

        pack->entries = (AssetEntry*)((uint8_t*)map + pack->header.index_offset);
        return pack;
}

void asset_pack_close(AssetPack *pack) {

    if (!pack) return;

    if (pack->mmap_data)
        munmap(pack->mmap_data, pack->mmap_size);

    free(pack);
}

static int entry_cmp(const void *a, const void *b) {

    const AssetEntry *ea = (const AssetEntry*)a;
    const AssetEntry *eb = (const AssetEntry*)b;

    return strcmp(ea->name, eb->name);
}

const AssetEntry *asset_find(const AssetPack *pack, const char *name) {

    AssetEntry key;
    memset(&key, 0, sizeof(key));
    strncpy(key.name, name, ASSET_NAME_MAX - 1);

    return bsearch(&key, pack->entries, pack->header.file_count,
                   sizeof(AssetEntry), entry_cmp);
}

uint8_t *asset_load(const AssetPack *pack, const char *name, uint32_t *out_size) {

    const AssetEntry *e = asset_find(pack, name);

    if (!e) return NULL;

    if (e->offset > pack->mmap_size ||

        e->offset + e->compressed_size > pack->mmap_size) {

        return NULL;
        }

        const uint8_t *src = (const uint8_t*)pack->mmap_data + e->offset;

    uint8_t *dst = malloc(e->original_size);

    if (!dst) return NULL;


    if (e->compression_type == COMP_NONE) {

        memcpy(dst, src, e->original_size);

    } else if (e->compression_type == COMP_LZ4) {

        int res = decompress_lz4(src, e->compressed_size, dst, e->original_size);

        if (res < 0) {
            free(dst);
            return NULL;
        }

    } else {
        free(dst);
        return NULL;
    }

    // CRC check:
    uint32_t crc = calculate_crc32(dst, e->original_size);
    if (crc != e->crc32) {
        fprintf(stderr, "❌ CRC mismatch for asset '%s'\n", name);
        free(dst);
        return NULL;
    }

    if (out_size) *out_size = e->original_size;
    return dst;
}

#endif
