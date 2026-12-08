#include "quirewise/lzma/lzma.h"

#include "internal/xz_dec.h"

uint32_t qwlzma_abi_version(void) {
    return QUIREWISE_LZMA_ABI_VERSION;
}

static int inflate_xz(const uint8_t *input, size_t input_size,
                      uint8_t *output, size_t output_size,
                      size_t memory_limit, int allow_prefix)
{
    size_t written = 0u;
    if (!input || !input_size || !memory_limit) return 0;
    if (!output && output_size != 0u) return 0;
    if (!qwlzma_xz_decode(input, input_size, output, output_size, memory_limit,
                      allow_prefix, &written))
        return 0;
    return allow_prefix ? 1 : written == output_size;
}

static int qwlzma_inflate_xz_impl(const uint8_t *input, size_t input_size,
                              uint8_t *output, size_t output_size,
                              size_t memory_limit){
    return inflate_xz(input, input_size, output, output_size, memory_limit, 0);
}
QwStatus qwlzma_inflate_xz(const uint8_t *input, size_t input_size,
                              uint8_t *output, size_t output_size,
                              size_t memory_limit) {
    return qwlzma_inflate_xz_impl(input, input_size, output, output_size, memory_limit)
               ? QW_STATUS_OK
               : QW_STATUS_ERR_FORMAT;
}


static int qwlzma_inflate_xz_prefix_impl(const uint8_t *input, size_t input_size,
                                     uint8_t *output, size_t output_size,
                                     size_t memory_limit){
    return inflate_xz(input, input_size, output, output_size, memory_limit, 1);
}
QwStatus qwlzma_inflate_xz_prefix(const uint8_t *input, size_t input_size,
                                     uint8_t *output, size_t output_size,
                                     size_t memory_limit) {
    return qwlzma_inflate_xz_prefix_impl(input, input_size, output, output_size, memory_limit)
               ? QW_STATUS_OK
               : QW_STATUS_ERR_FORMAT;
}

