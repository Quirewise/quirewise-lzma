/*
 * lzmacmd: decode an XZ stream.
 *
 *   lzmacmd decode <in.xz> <out> --size BYTES [--memory BYTES] [--prefix]
 *   lzmacmd --version
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "quirewise/lzma/lzma.h"

enum {
    LZMA_EXIT_OK = 0,
    LZMA_EXIT_USAGE = 2,
    LZMA_EXIT_FORMAT = 4,
    LZMA_EXIT_IO = 5,
    LZMA_EXIT_RESOURCE = 6
};

static unsigned char *read_all(const char *path, size_t *out_size) {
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
    if (length < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    data = (unsigned char *)malloc(length > 0 ? (size_t)length : 1u);
    if (data != NULL && length > 0 &&
        fread(data, 1, (size_t)length, file) != (size_t)length) {
        free(data);
        data = NULL;
    }
    fclose(file);
    if (data != NULL) {
        *out_size = (size_t)length;
    }
    return data;
}

int main(int argc, char **argv) {
    size_t size = 0;
    size_t output_size = 0;
    size_t memory_limit = 64u * 1024u * 1024u;
    int have_size = 0;
    int prefix = 0;
    unsigned char *data;
    unsigned char *output;
    size_t index;
    FILE *out;
    QwStatus ok;

    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        printf("lzmacmd 0.9.0 (abi %u)\n", (unsigned)qwlzma_abi_version());
        return LZMA_EXIT_OK;
    }
    if (argc < 4 || strcmp(argv[1], "decode") != 0) {
        fprintf(stderr,
                "usage: lzmacmd decode <in.xz> <out> --size BYTES "
                "[--memory BYTES] [--prefix]\n"
                "       lzmacmd --version\n");
        return LZMA_EXIT_USAGE;
    }
    for (index = 4; index < (size_t)argc; index++) {
        if (strcmp(argv[index], "--size") == 0 && index + 1 < (size_t)argc) {
            output_size = (size_t)strtoull(argv[++index], NULL, 10);
            have_size = 1;
        } else if (strcmp(argv[index], "--memory") == 0 &&
                   index + 1 < (size_t)argc) {
            memory_limit = (size_t)strtoull(argv[++index], NULL, 10);
        } else if (strcmp(argv[index], "--prefix") == 0) {
            prefix = 1;
        } else {
            fprintf(stderr, "lzmacmd: unknown option %s\n", argv[index]);
            return LZMA_EXIT_USAGE;
        }
    }
    if (!have_size || output_size == 0u || memory_limit == 0u) {
        fprintf(stderr, "lzmacmd: --size BYTES is required\n");
        return LZMA_EXIT_USAGE;
    }
    data = read_all(argv[2], &size);
    if (data == NULL) {
        fprintf(stderr, "lzmacmd: cannot read %s\n", argv[2]);
        return LZMA_EXIT_IO;
    }
    output = (unsigned char *)malloc(output_size);
    if (output == NULL) {
        free(data);
        return LZMA_EXIT_RESOURCE;
    }
    ok = prefix ? qwlzma_inflate_xz_prefix(data, size, output, output_size,
                                           memory_limit)
                : qwlzma_inflate_xz(data, size, output, output_size,
                                    memory_limit);
    free(data);
    if (ok != QW_STATUS_OK) {
        free(output);
        fprintf(stderr, "lzmacmd: cannot decode %s\n", argv[2]);
        return LZMA_EXIT_FORMAT;
    }
    out = fopen(argv[3], "wb");
    if (out == NULL) {
        free(output);
        return LZMA_EXIT_IO;
    }
    if (fwrite(output, 1, output_size, out) != output_size ||
        fclose(out) != 0) {
        free(output);
        return LZMA_EXIT_IO;
    }
    free(output);
    return LZMA_EXIT_OK;
}
