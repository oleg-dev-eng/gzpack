#include "core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <microhttpd.h>
#include <zlib.h>

#ifndef APP_VERSION
#define APP_VERSION "unknown"
#endif

#define DEFAULT_LEVEL 6
#define BUF_SIZE (64 * 1024 * 1024)
#define PORT 8080

// --- HTTP СЕРВЕР ---
static enum MHD_Result answer_to_connection(void *cls, struct MHD_Connection *connection,
                                            const char *url, const char *method,
                                            const char *version, const char *upload_data,
                                            size_t *upload_data_size, void **con_cls)
{
    (void)cls;
    (void)method;
    (void)version;
    (void)upload_data;
    (void)upload_data_size;
    (void)con_cls;

    struct MHD_Response *response;
    int ret;

    if (strcmp(url, "/health") == 0 || strcmp(url, "/ready") == 0) {
        const char *page = "OK"; // Переменная объявлена внутри блока
        response = MHD_create_response_from_buffer(strlen(page), (void*)page, MHD_RESPMEM_PERSISTENT);
        ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
        MHD_destroy_response(response);
        return ret;
    }

    if (strcmp(url, "/version") == 0) {
        char ver_str[64];
        snprintf(ver_str, sizeof(ver_str), "gzpack %s", APP_VERSION);
        response = MHD_create_response_from_buffer(strlen(ver_str), (void*)ver_str, MHD_RESPMEM_MUST_COPY);
        ret = MHD_queue_response(connection, MHD_HTTP_OK, response);
        MHD_destroy_response(response);
        return ret;
    }

    return MHD_NO;
}

static void start_server(void)
{
    const struct MHD_Daemon *daemon; // Теперь константа
    daemon = MHD_start_daemon(MHD_USE_INTERNAL_POLLING_THREAD, PORT, NULL, NULL,
                              &answer_to_connection, NULL, MHD_OPTION_END);
    if (NULL == daemon) {
        fprintf(stderr, "Failed to start server\n");
        exit(1);
    }
    printf("Server running on port %d\n", PORT);
    while (1) { sleep(1); }
}
// -------------------

static void usage(void)
{
    printf("Usage: gzpack <command> [options]\n"
           "Commands:\n"
           "  compress <in> <out> [level]   Сжать файл (level 1..9)\n"
           "  decompress <in> <out>         Распаковать файл\n"
           "  crc32 <file>                  Посчитать CRC32\n"
           "  serve                         Запустить HTTP-сервер\n"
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

    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) { usage(); return 0; }
    if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-V") == 0) {
        printf("gzpack %s\n", APP_VERSION); return 0;
    }
    if (strcmp(argv[1], "serve") == 0) {
        start_server(); return 0;
    }

    if (strcmp(argv[1], "compress") == 0) {
        if (argc < 4) { usage(); return 1; }
        int level = (argc >= 5) ? atoi(argv[4]) : DEFAULT_LEVEL;
        if (level < 1 || level > 9) { fprintf(stderr, "gzpack: level must be 1..9\n"); return 1; }

        uint8_t *in = NULL; size_t in_len = 0;
        if (read_file(argv[2], &in, &in_len) != 0) return 1;

        size_t out_cap = compressBound((uLong)in_len);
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

        uint8_t *tmp = realloc(out, out_len);
        if (tmp != NULL) {
            out = tmp;
        }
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
