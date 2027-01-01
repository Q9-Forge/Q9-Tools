// SPDX-License-Identifier: MIT
/* Decode a PNG or JPEG and load it into the shared WINMAN desktop. */
#include <programs/user.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#define STBI_NO_THREAD_LOCALS
#define STBI_NO_SIMD
#define STBI_NO_STDIO
#define STBI_NO_FAILURE_STRINGS
#define STBI_MAX_DIMENSIONS 8192
#define STBI_ASSERT(expr) ((void)sizeof(expr))
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "vendor/stb_image.h"
#pragma GCC diagnostic pop

enum { MAX_WIDTH = 1920, MAX_HEIGHT = 1080, MAX_PIXELS = 16000000 };

static uint8_t *decode(FILE *file, int *width, int *height)
{
    if (fseek(file, 0, SEEK_END))
        return NULL;
    long size = ftell(file);
    if (size <= 0 || size > 32 * 1024 * 1024 || fseek(file, 0, SEEK_SET))
        return NULL;
    uint8_t *image = malloc((size_t)size);
    if (!image)
        return NULL;
    uint8_t *pixels = NULL;
    int components;
    if (fread(image, 1, (size_t)size, file) == (size_t)size &&
        stbi_info_from_memory(image, (int)size, width, height, &components) &&
        *width > 0 && *height > 0 && *width <= MAX_PIXELS / *height)
        pixels = stbi_load_from_memory(image, (int)size, width, height, &components, 3);
    free(image);
    return pixels;
}

static int send(int fd, const uint8_t *bytes, size_t length)
{
    while (length) {
        size_t count = length > 1024 ? 1024 : length;
        int64_t written = call3(Q9A_I_WRITE, fd, (uintptr_t)bytes, count).value;
        if (written <= 0)
            return 0;
        bytes += written;
        length -= (size_t)written;
    }
    return 1;
}

static void fit(unsigned width, unsigned height, unsigned *out_width, unsigned *out_height)
{
    *out_width = width;
    *out_height = height;
    if (width <= MAX_WIDTH && height <= MAX_HEIGHT)
        return;
    if (width * MAX_HEIGHT >= height * MAX_WIDTH) {
        *out_width = MAX_WIDTH;
        *out_height = height * MAX_WIDTH / width;
        if (!*out_height) *out_height = 1;
    } else {
        *out_height = MAX_HEIGHT;
        *out_width = width * MAX_HEIGHT / height;
        if (!*out_width) *out_width = 1;
    }
}

static int present(int fd, uint8_t *pixels, unsigned width, unsigned height,
                   unsigned slot, unsigned select_code)
{
    unsigned w, h;
    fit(width, height, &w, &h);
    if (w != width || h != height) {
        /* Sampling only moves pixels toward the start of the buffer. */
        for (unsigned y = 0; y < h; ++y) {
            const uint8_t *source = pixels + 3 * ((2 * y + 1) * height / (2 * h)) * width;
            for (unsigned x = 0; x < w; ++x) {
                unsigned sx = (2 * x + 1) * width / (2 * w);
                memmove(pixels + 3 * (y * w + x), source + 3 * sx, 3);
            }
        }
    }
    unsigned length = 3 * w * h;
    const uint8_t header[] = {27, 0x6e, 0xce, slot, 0x89,
        w >> 8, w, h >> 8, h, length >> 24, length >> 16, length >> 8, length};
    if (!send(fd, header, sizeof header) || !send(fd, pixels, length))
        return 0;

    struct q9a_gp_list list = {0};
    do {
        if (call4(Q9A_I_GETSTT, fd, Q9A_SS_GPLIST, (uintptr_t)&list, sizeof list).value < 0)
            return 0;
        for (unsigned i = 0; i < list.count; ++i) {
            const struct q9a_gp_info *entry = &list.slots[i];
            if (entry->key == (0xce00 | slot) && entry->format == 0x89 && !entry->loading &&
                entry->width == w && entry->height == h) {
                const uint8_t select[] = {27, select_code, 0xce, slot};
                return send(fd, select, sizeof select);
            }
        }
    } while (list.cursor);
    return 0;
}

int main(int argc, char **argv)
{
    const char *target = "/term";
    unsigned slot = 1, select_code = 0x68;
    if (argc == 4 && !strcmp(argv[1], "--window")) {
        char *end;
        unsigned long unit = !strncmp(argv[2], "/w", 2) && argv[2][2] >= '1' && argv[2][2] <= '9' ?
                             strtoul(argv[2] + 2, &end, 10) : 0;
        if (!unit || unit > 254 || *end) {
            fputs("wallpaper: expected a window path such as /w2\n", stderr);
            return 1;
        }
        target = argv[2];
        slot = (unsigned)unit + 1;
        select_code = 0x69;
        argv += 2;
        argc -= 2;
    }
    if (argc != 2 || !strcmp(argv[1], "-?") || !strcmp(argv[1], "--help")) {
        puts("Usage: wallpaper [--window /wN] <PNG-or-JPEG> | --clear");
        return argc != 2;
    }
    int fd = call(Q9A_I_OPEN, (uintptr_t)target, 3).value;
    if (fd < 0) {
        fprintf(stderr, "wallpaper: cannot open %s\n", target);
        return 1;
    }
    struct q9a_gp_list probe = {0};
    if (call4(Q9A_I_GETSTT, fd, Q9A_SS_GPLIST, (uintptr_t)&probe, sizeof probe).value < 0) {
        fputs("wallpaper: requires a WINMAN console\n", stderr);
        call(Q9A_I_CLOSE, fd, 0);
        return 1;
    }
    int ok = 0;
    if (!strcmp(argv[1], "--clear")) {
        const uint8_t clear[] = {27, select_code, 0, 0, 27, 0x2a, 0xce, slot};
        ok = send(fd, clear, sizeof clear);
    } else {
        FILE *file = fopen(argv[1], "rb");
        if (!file) {
            fprintf(stderr, "wallpaper: cannot open %s\n", argv[1]);
            call(Q9A_I_CLOSE, fd, 0);
            return 1;
        }
        int width, height;
        uint8_t *pixels = decode(file, &width, &height);
        fclose(file);
        if (!pixels) {
            fputs("wallpaper: expected a PNG or JPEG of at most 16 million pixels\n", stderr);
            call(Q9A_I_CLOSE, fd, 0);
            return 1;
        }
        ok = present(fd, pixels, (unsigned)width, (unsigned)height, slot, select_code);
        stbi_image_free(pixels);
    }
    call(Q9A_I_CLOSE, fd, 0);
    if (!ok) fputs("wallpaper: WINMAN did not accept the image\n", stderr);
    return !ok;
}
