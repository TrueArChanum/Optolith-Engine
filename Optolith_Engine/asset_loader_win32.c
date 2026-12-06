
// asset_loader_win32.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifdef _WIN32

#include "asset_loader.h"
#include "asset_format.h"
#include "asset_utils.h"

#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct AssetPack {
    AssetHeader header;
    AssetEntry *entries;   // points into mapped view
    void       *mmap_data;
    size_t      mmap_size;
    HANDLE      file_handle;
    HANDLE      mapping_handle;
};

AssetPack *asset_pack_open(const char *path) {

    HANDLE hFile = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    if (hFile == INVALID_HANDLE_VALUE) {
        return NULL;
    }

    LARGE_INTEGER size;
    if (!GetFileSizeEx(hFile, &size) || size.QuadPart < (LONGLONG)sizeof(AssetHeader)) {
        CloseHandle(hFile);
        return NULL;
    }

    HANDLE hMap = CreateFileMappingA(
        hFile,
        NULL,
        PAGE_READONLY,
        0, 0,
        NULL
    );
    if (!hMap) {
        CloseHandle(hFile);
        return NULL;
    }

    void *view = MapViewOfFile(
        hMap,
        FILE_MAP_READ,
        0, 0,
        0
    );
    if (!view) {
        CloseHandle(hMap);
        CloseHandle(hFile);
        return NULL;
    }

    AssetPack *pack = (AssetPack*)calloc(1, sizeof(AssetPack));
    if (!pack) {
        UnmapViewOfFile(view);
        CloseHandle(hMap);
        CloseHandle(hFile);
        return NULL;
    }

    pack->mmap_data = view;
    pack->mmap_size = (size_t)size.QuadPart;
    pack->file_handle = hFile;
    pack->mapping_handle = hMap;

    memcpy(&pack->header, view, sizeof(AssetHeader));

    if (pack->header.magic != ASSET_MAGIC || pack->header.version != 1) {
        UnmapViewOfFile(view);
        CloseHandle(hMap);
        CloseHandle(hFile);
        free(pack);
        return NULL;
    }

    size_t index_bytes = (size_t)pack->header.file_count * sizeof(AssetEntry);

    if (pack->header.index_offset > pack->mmap_size ||
        pack->header.index_offset + index_bytes > pack->mmap_size) {

        UnmapViewOfFile(view);
    CloseHandle(hMap);
    CloseHandle(hFile);
    free(pack);
    return NULL;
        }

        pack->entries = (AssetEntry*)((uint8_t*)view + pack->header.index_offset);
        return pack;
}

void asset_pack_close(AssetPack *pack) {

    if (!pack) return;

    if (pack->mmap_data)
        UnmapViewOfFile(pack->mmap_data);

    if (pack->mapping_handle)
        CloseHandle(pack->mapping_handle);

    if (pack->file_handle)
        CloseHandle(pack->file_handle);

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

    return (const AssetEntry*)bsearch(
        &key,
        pack->entries,
        pack->header.file_count,
        sizeof(AssetEntry),
                                      entry_cmp
    );
}

uint8_t *asset_load(const AssetPack *pack, const char *name, uint32_t *out_size) {

    const AssetEntry *e = asset_find(pack, name);
    if (!e) return NULL;

    if (e->offset > pack->mmap_size ||
        e->offset + e->compressed_size > pack->mmap_size) {
        return NULL;
        }

        const uint8_t *src = (const uint8_t*)pack->mmap_data + e->offset;

    uint8_t *dst = (uint8_t*)malloc(e->original_size);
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

