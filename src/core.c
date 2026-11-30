#include "core.h"
#include <zlib.h>
#include <string.h>

int gz_compress(const uint8_t *in, size_t in_len,
                uint8_t *out, size_t *out_len, int level)
{
    if (!in || !out || !out_len) return 1;
    if (level < 1 || level > 9) return 2;

    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    if (deflateInit(&strm, level) != Z_OK) return 3;

    strm.next_in  = (Bytef *)in;
    strm.avail_in = (uInt)in_len;
    strm.next_out = out;
    strm.avail_out = (uInt)*out_len;

    int ret = deflate(&strm, Z_FINISH);
    if (ret != Z_STREAM_END) { deflateEnd(&strm); return 4; }

    *out_len = strm.total_out;
    deflateEnd(&strm);
    return 0;
}

int gz_decompress(const uint8_t *in, size_t in_len,
                  uint8_t *out, size_t *out_len)
{
    if (!in || !out || !out_len) return 1;

    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    if (inflateInit(&strm) != Z_OK) return 3;

    strm.next_in  = (Bytef *)in;
    strm.avail_in = (uInt)in_len;
    strm.next_out = out;
    strm.avail_out = (uInt)*out_len;

    int ret = inflate(&strm, Z_FINISH);
    if (ret != Z_STREAM_END) { inflateEnd(&strm); return 4; }

    *out_len = strm.total_out;
    inflateEnd(&strm);
    return 0;
}

uint32_t gz_crc32(const uint8_t *data, size_t len)
{
    return (uint32_t)crc32(0L, data, (uInt)len);
}
// Модуль ядра готов
