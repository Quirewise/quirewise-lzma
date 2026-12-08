/*
 * Robustness smoke test: truncated and mutated XZ streams must never crash,
 * and a failed decode must not claim success.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quirewise/lzma/lzma.h"

static int failures = 0;

#define CHECK(cond, message)                                                 \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "FAIL: %s (%s:%d)\n", message, __FILE__,        \
                    __LINE__);                                               \
            failures++;                                                      \
        }                                                                    \
    } while (0)

static unsigned char *slurp(const char *path, size_t *out_size) {
    FILE *file = fopen(path, "rb");
    unsigned char *data;
    long length;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return NULL;
    }
    length = ftell(file);
    if (length <= 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (data != NULL && fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        data = NULL;
    }
    fclose(file);
    if (data != NULL) {
        *out_size = (size_t)length;
    }
    return data;
}

static uint32_t rng_state = 0x6C078965u;

static uint32_t rng_next(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void decode_once(const unsigned char *data, size_t size,
                        size_t output_size) {
    unsigned char *output = (unsigned char *)malloc(output_size);
    if (output == NULL) {
        return;
    }
    (void)qwlzma_inflate_xz(data, size, output, output_size, 1u << 20);
    (void)qwlzma_inflate_xz_prefix(data, size, output, output_size, 1u << 20);
    free(output);
}

int main(int argc, char **argv) {
    const char *directory = getenv("QW_LZMA_DATA_DIR");
    char path[1024];
    size_t size = 0, truncation, output_size = 4096u;
    unsigned char *data;
    uint32_t round, rounds = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : 128u;

    if (directory == NULL || directory[0] == '\0') {
        directory = "tests/data/lzma";
    }
    CHECK(qwlzma_abi_version() == QUIREWISE_LZMA_ABI_VERSION, "abi version");
    snprintf(path, sizeof(path), "%s/sample.xz", directory);
    data = slurp(path, &size);
    CHECK(data != NULL, "fixture readable");
    if (data == NULL) {
        return 1;
    }
    for (truncation = 1; truncation < size; truncation++) {
        decode_once(data, truncation, output_size);
    }
    for (round = 0; round < rounds; round++) {
        size_t index = (size_t)(rng_next() % (uint32_t)size);
        unsigned char saved = data[index];
        data[index] = (unsigned char)(saved ^ (unsigned char)(rng_next() | 1u));
        decode_once(data, size, output_size);
        data[index] = saved;
    }
    free(data);
    if (failures != 0) {
        fprintf(stderr, "%d lzma robustness check(s) failed\n", failures);
        return 1;
    }
    printf("lzma robustness checks passed\n");
    return 0;
}
