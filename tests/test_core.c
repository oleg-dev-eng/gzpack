#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "core.h"

int tests_passed = 0;
int tests_failed = 0;

#define ASSERT_EQ(a, b, msg) do { \
    if ((a) != (b)) { \
        printf("FAIL: %s (expected %d, got %d)\n", msg, (int)(b), (int)(a)); \
        tests_failed++; \
    } else { \
        tests_passed++; \
    } \
} while (0)

#define ASSERT_STR_EQ(a, b, len, msg) do { \
    if (memcmp((a), (b), (len)) != 0) { \
        printf("FAIL: %s\n", msg); \
        tests_failed++; \
    } else { \
        tests_passed++; \
    } \
} while (0)

void test_compress_decompress() {
    const char *text = "Hello, world! This is a test string for compression.";
    size_t in_len = strlen(text);
    uint8_t in[128];
    memcpy(in, text, in_len);

    uint8_t out[256];
    size_t out_len = sizeof(out);
    
    // Сжатие
    int rc = gz_compress(in, in_len, out, &out_len, 9);
    ASSERT_EQ(rc, 0, "Compress should return 0");
    ASSERT_EQ(out_len > 0, 1, "Compressed length should be > 0");

    // Распаковка
    uint8_t decompressed[256];
    size_t decomp_len = sizeof(decompressed);
    rc = gz_decompress(out, out_len, decompressed, &decomp_len);
    ASSERT_EQ(rc, 0, "Decompress should return 0");
    ASSERT_EQ(decomp_len, in_len, "Decompressed length should match original");
    ASSERT_STR_EQ(in, decompressed, in_len, "Decompressed data should match original");
}

void test_empty_input() {
    uint8_t in[1] = {0};
    uint8_t out[128];
    size_t out_len = sizeof(out);
    
    int rc = gz_compress(in, 0, out, &out_len, 6);
    ASSERT_EQ(rc, 0, "Compress empty should return 0");
    
    uint8_t decompressed[128];
    size_t decomp_len = sizeof(decompressed);
    rc = gz_decompress(out, out_len, decompressed, &decomp_len);
    ASSERT_EQ(rc, 0, "Decompress empty should return 0");
    ASSERT_EQ(decomp_len, 0, "Decompressed empty length should be 0");
}

void test_invalid_level() {
    uint8_t in[10] = "test";
    uint8_t out[128];
    size_t out_len = sizeof(out);
    
    int rc = gz_compress(in, 4, out, &out_len, 0); // уровень 0 недопустим
    ASSERT_EQ(rc, 2, "Invalid level should return error 2");
    
    rc = gz_compress(in, 4, out, &out_len, 10); // уровень 10 недопустим
    ASSERT_EQ(rc, 2, "Invalid level should return error 2");
}

void test_crc32() {
    const char *data = "123456789";
    uint32_t crc = gz_crc32((const uint8_t*)data, strlen(data));
    // CRC32 для "123456789" равен 0xCBF43926
    ASSERT_EQ(crc, 0xCBF43926, "CRC32 should match known value");
}

void test_null_pointers() {
    uint8_t out[128];
    size_t out_len = sizeof(out);
    
    int rc = gz_compress(NULL, 10, out, &out_len, 6);
    ASSERT_EQ(rc, 1, "Compress with NULL input should return 1");
    
    rc = gz_compress((uint8_t*)"test", 4, NULL, &out_len, 6);
    ASSERT_EQ(rc, 1, "Compress with NULL output should return 1");
}

int main() {
    printf("Running tests...\n");
    test_compress_decompress();
    test_empty_input();
    test_invalid_level();
    test_crc32();
    test_null_pointers();
    
    printf("\nResults: %d passed, %d failed\n", tests_passed, tests_failed);
    return (tests_failed == 0) ? 0 : 1;
}
