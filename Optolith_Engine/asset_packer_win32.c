
// asset_packer_win32.c

/*
 * Part of Optolith
 * Copyright (c) 2025 & 2026 ArChanum
 */

#ifdef _WIN32

#include "asset_packer.h"
#include "asset_format.h"
#include "asset_utils.h"

#include <windows.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

typedef struct {
    char *full_path;
    char *virtual_name;
} AssetFile;

typedef struct {
    uint32_t  count;
    AssetFile *files;
} AssetFileList;

static const char *get_ext(const char *name) {
    const char *dot = strrchr(name, '.');
    return dot ? dot : "";
}

static int ext_eq(const char *ext, const char *want) {
    while (*ext && *want) {
        if (tolower((unsigned char)*ext) != tolower((unsigned char)*want))
            return 0;
        ext++; want++;
    }
    return *ext == '\0' && *want == '\0';
}

static int is_png(const char *name)  { return ext_eq(get_ext(name), ".png"); }
static int is_ogg(const char *name)  { return ext_eq(get_ext(name), ".ogg"); }
static int is_wav(const char *name)  { return ext_eq(get_ext(name), ".wav"); }
static int is_txt(const char *name)  { return ext_eq(get_ext(name), ".txt"); }
static int is_ttf(const char *name)  { return ext_eq(get_ext(name), ".ttf"); }
static int is_vert(const char* name) { return ext_eq(get_ext(name), ".vert");}
static int is_frag(const char* name) { return ext_eq(get_ext(name), ".frag");}

static uint8_t *read_file(const char *path, uint32_t *out_size) {

    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    if (size < 0) { fclose(f); return NULL; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return NULL; }

    uint8_t *buf = (uint8_t*)malloc((size_t)size);
    if (!buf) { fclose(f); return NULL; }

    size_t rd = fread(buf, 1, (size_t)size, f);
    fclose(f);

    if (rd != (size_t)size) {
        free(buf);
        return NULL;
    }

    *out_size = (uint32_t)size;
    return buf;
}

static void collect_assets(const char *dir, const char *prefix, AssetFileList *list) {

    char search[MAX_PATH];
    snprintf(search, sizeof(search), "%s\\*", dir);

    WIN32_FIND_DATAA ffd;
    HANDLE hFind = FindFirstFileA(search, &ffd);
    if (hFind == INVALID_HANDLE_VALUE) {
        fprintf(stderr, "Cannot open dir: %s\n", dir);
        return;
    }

    do {
        const char *name = ffd.cFileName;

        if (!strcmp(name, ".") || !strcmp(name, ".."))
            continue;

        char full[MAX_PATH];
        snprintf(full, sizeof(full), "%s\\%s", dir, name);

        if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {

            size_t len = strlen(prefix) + strlen(name) + 2;
            char *new_prefix = (char*)malloc(len);
            snprintf(new_prefix, len, "%s%s/", prefix, name);

            collect_assets(full, new_prefix, list);

            free(new_prefix);

        } else {

            size_t len = strlen(prefix) + strlen(name) + 1;
            char *virt = (char*)malloc(len);
            snprintf(virt, len, "%s%s", prefix, name);

            list->count++;
            list->files = (AssetFile*)realloc(list->files, list->count * sizeof(AssetFile));
            list->files[list->count - 1].full_path = _strdup(full);
            list->files[list->count - 1].virtual_name = virt;
        }

    } while (FindNextFileA(hFind, &ffd));

    FindClose(hFind);
}

static int entry_cmp(const void *a, const void *b) {

    const AssetEntry *ea = (const AssetEntry*)a;
    const AssetEntry *eb = (const AssetEntry*)b;
    return strcmp(ea->name, eb->name);
}

void pack_assets(const char *input_dir, const char *output_file) {

    AssetFileList list = {0, NULL};
    collect_assets(input_dir, "", &list);

    if (list.count == 0) {
        fprintf(stderr, "No assets found in '%s'\n", input_dir);
        return;
    }

    FILE *out = fopen(output_file, "wb");
    if (!out) {
        perror("fopen");
        return;
    }

    AssetHeader header = {
        .magic = ASSET_MAGIC,
        .version = 1,
        .file_count = list.count,
        .index_offset = sizeof(AssetHeader)
    };

    size_t index_size = sizeof(AssetEntry) * list.count;

    if (fseek(out, (long)(header.index_offset + index_size), SEEK_SET) != 0) {
        fclose(out);
        return;
    }

    AssetEntry *entries = (AssetEntry*)calloc(list.count, sizeof(AssetEntry));
    if (!entries) {
        fclose(out);
        return;
    }

    uint64_t total_orig = 0, total_comp = 0;

    for (uint32_t i = 0; i < list.count; ++i) {

        const char *path = list.files[i].full_path;
        const char *name = list.files[i].virtual_name;

        uint32_t orig_size = 0;
        uint8_t *data = read_file(path, &orig_size);
        if (!data) {
            fprintf(stderr, "Failed to read %s\n", path);
            continue;
        }

        uint32_t crc = calculate_crc32(data, orig_size);
        uint8_t *comp = NULL;
        uint32_t comp_size = 0;
        uint8_t comp_type = COMP_NONE;

        if (is_png(name) || is_ogg(name) || is_wav(name) || is_ttf(name) || is_txt(name) ||
            is_vert(name) || is_frag(name)) {

            comp_type = COMP_NONE;
            comp_size = orig_size;
            comp = (uint8_t*)malloc(orig_size);
            if (!comp) {
                free(data);
                continue;
            }
            memcpy(comp, data, orig_size);

        } else {

            comp_type = COMP_LZ4;
            comp = compress_lz4(data, orig_size, &comp_size);
            if (!comp) {
                fprintf(stderr, "Compression failed for %s\n", path);
                free(data);
                continue;
            }
        }

        long pos = ftell(out);
        if (pos < 0) {
            free(data);
            free(comp);
            continue;
        }

        fwrite(comp, 1, comp_size, out);

        AssetEntry *e = &entries[i];
        memset(e, 0, sizeof(*e));
        strncpy(e->name, name, ASSET_NAME_MAX - 1);

        e->offset = (uint32_t)pos;
        e->compressed_size = comp_size;
        e->original_size = orig_size;
        e->crc32 = crc;
        e->compression_type = comp_type;

        total_orig += orig_size;
        total_comp += comp_size;

        free(data);
        free(comp);
    }

    qsort(entries, list.count, sizeof(AssetEntry), entry_cmp);

    if (fseek(out, 0, SEEK_SET) == 0) {
        fwrite(&header, 1, sizeof(header), out);
        fwrite(entries, 1, index_size, out);
    }

    fclose(out);
    free(entries);

    for (uint32_t i = 0; i < list.count; ++i) {
        free(list.files[i].full_path);
        free(list.files[i].virtual_name);
    }
    free(list.files);

    printf("Packed %u assets: %llu → %llu bytes (%.1f%%)\n",
           list.count,
           (unsigned long long)total_orig,
           (unsigned long long)total_comp,
           total_orig ? (total_comp * 100.0 / total_orig) : 0.0);
}
#endif
