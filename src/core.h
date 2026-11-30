#ifndef GZPACK_CORE_H
#define GZPACK_CORE_H

#include <stddef.h>
#include <stdint.h>

int gz_compress(const uint8_t *in, size_t in_len,
                uint8_t *out, size_t *out_len, int level);
int gz_decompress(const uint8_t *in, size_t in_len,
                  uint8_t *out, size_t *out_len);
uint32_t gz_crc32(const uint8_t *data, size_t len);

#endif
