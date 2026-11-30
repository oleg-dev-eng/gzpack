#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

#ifndef APP_VERSION
#define APP_VERSION "unknown"
#endif

#define DEFAULT_LEVEL 6
#define BUF_SIZE (64 * 1024 * 1024)

static void usage(void)
{
    printf("Usage: gzpack <command> [options]\n"
           "Commands:\n"
           "  compress <in> <out> [level]   Сжать файл (level 1..9)\n"
           "  decompress <in> <out>         Распаковать файл\n"
           "  crc32 <file>                  Посчитать CRC32\n"
           "Options:\n"
           "  --help, -h                    Показать справку\n"
           "  --version, -V                 Показать версию\n");
}

static int read_file(const char *path, uint8_t **buf, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) { perror(path); return 1; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 1; }
    long sz = ftell(f);
    if (sz < 0) { fclose(f); return 1; }
    rewind(f);
    uint8_t *p = malloc((size_t)sz);
    if (!p) { fclose(f); return 1; }
    if (fread(p, 1, (size_t)sz, f) != (size_t)sz) { free(p); fclose(f); return 1; }
    fclose(f);
    *buf = p; *len = (size_t)sz;
    return 0;
}

static int write_file(const char *path, const uint8_t *buf, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); return 1; }
    if (fwrite(buf, 1, len, f) != len) { fclose(f); return 1; }
    fclose(f);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2) { usage(); return 1; }

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        usage(); return 0;
    }
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0) {
        printf("gzpack %s\n", APP_VERSION); return 0;
    }

    if (strcmp(argv[1], "compress") == 0) {
        if (argc < 4) { usage(); return 1; }
        int level = (argc >= 5) ? atoi(argv[4]) : DEFAULT_LEVEL;
        if (level < 1 || level > 9) { fprintf(stderr, "gzpack: level must be 1..9\n"); return 1; }

        uint8_t *in = NULL; size_t in_len = 0;
        if (read_file(argv[2], &in, &in_len) != 0) return 1;

        size_t out_cap = compressBound((size_t)in_len);
        uint8_t *out = malloc(out_cap);
        if (!out) { free(in); return 1; }

        size_t out_len = out_cap;
        int rc = gz_compress(in, in_len, out, &out_len, level);
        free(in);
        if (rc != 0) { free(out); fprintf(stderr, "gzpack: compress failed (%d)\n", rc); return 1; }

        rc = write_file(argv[3], out, out_len);
        free(out);
        return rc;
    }

    if (strcmp(argv[1], "decompress") == 0) {
        if (argc < 4) { usage(); return 1; }
        uint8_t *in = NULL; size_t in_len = 0;
        if (read_file(argv[2], &in, &in_len) != 0) return 1;

        uint8_t *out = malloc(BUF_SIZE);
        if (!out) { free(in); return 1; }

        size_t out_len = BUF_SIZE;
        int rc = gz_decompress(in, in_len, out, &out_len);
        free(in);
        if (rc != 0) { free(out); fprintf(stderr, "gzpack: decompress failed (%d)\n", rc); return 1; }

        rc = write_file(argv[3], out, out_len);
        free(out);
        return rc;
    }

    if (strcmp(argv[1], "crc32") == 0) {
        if (argc < 3) { usage(); return 1; }
        uint8_t *in = NULL; size_t in_len = 0;
        if (read_file(argv[2], &in, &in_len) != 0) return 1;
        printf("%08x\n", gz_crc32(in, in_len));
        free(in);
        return 0;
    }

    fprintf(stderr, "gzpack: unknown command '%s'\n", argv[1]);
    usage();
    return 1;
}
