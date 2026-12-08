#ifndef QUIREWISE_LZMA_H
#define QUIREWISE_LZMA_H

/*
 * XZ / 7z / LZMA decoders, first-party implementation.
 *
 * Dependency: Quirewise::Deflate only, because a 7z coder chain may end in a
 * DEFLATE coder. Nothing else is linked; there is no liblzma.
 *
 * Coverage:
 *   XZ (ISO/IEC 34712.1 / .xz)   - full stream decode with CRC-64/SHA-256
 *                                  integrity checks, BCJ filters, LZMA2,
 *                                  and prefix decoding (stop when full)
 *   7z coder chains              - copy, delta, BCJ x86/PPC/IA64/ARM/ARMThumb/
 *                                  SPARC, LZMA1, LZMA2, DEFLATE coders
 *   raw LZMA1 / LZMA2            - properties parsing and decode
 *
 * Not provided: encoding, encrypted archives, and multi-stream XZ
 * concatenation.
 */

#include "quirewise/types/status.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Bumped only for ABI-incompatible changes to the declarations below. */
#define QUIREWISE_LZMA_ABI_VERSION 1u

/* 7z coder method ids (the same values the container format uses). */
enum {
    QWLZMA_7Z_COPY_METHOD = 0x00u,
    QWLZMA_7Z_DELTA_METHOD = 0x03u,
    QWLZMA_7Z_LZMA1_METHOD = 0x030101u,
    QWLZMA_7Z_LZMA2_METHOD = 0x21u,
    QWLZMA_7Z_DEFLATE_METHOD = 0x040108u,
    QWLZMA_7Z_X86_METHOD = 0x03030103u,
    QWLZMA_7Z_POWERPC_METHOD = 0x03030205u,
    QWLZMA_7Z_IA64_METHOD = 0x03030401u,
    QWLZMA_7Z_ARM_METHOD = 0x03030501u,
    QWLZMA_7Z_ARMTHUMB_METHOD = 0x03030701u,
    QWLZMA_7Z_SPARC_METHOD = 0x03030805u
};

enum { QWLZMA_7Z_MAX_CODERS = 4u };

/* One coder in a 7z filter chain, in encoding order (last coder decodes first).
 * `properties` points into the caller's parse buffer. */
typedef struct QwLzma7zCoder {
    uint32_t method;
    const uint8_t *properties;
    size_t properties_size;
} QwLzma7zCoder;

uint32_t qwlzma_abi_version(void);

/*
 * Decodes one complete XZ stream into exactly `output_size` bytes.
 * `memory_limit` caps decoder-owned allocations. Returns 1 on success.
 * Input and output buffers must not overlap.
 */
QwStatus qwlzma_inflate_xz(const uint8_t *input, size_t input_size,
                      uint8_t *output, size_t output_size,
                      size_t memory_limit);

/*
 * Decodes an XZ stream prefix into exactly `output_size` bytes, stopping when
 * the output fills (the trailer and remaining input may be unvalidated).
 */
QwStatus qwlzma_inflate_xz_prefix(const uint8_t *input, size_t input_size,
                             uint8_t *output, size_t output_size,
                             size_t memory_limit);

/*
 * Decodes a 7z coder chain. `coders` is the chain as stored in the archive
 * header; `coder_count` must be 1..QWLZMA_7Z_MAX_CODERS. Returns 1 on success.
 */
QwStatus qwlzma_inflate_7z_chain(const QwLzma7zCoder *coders, size_t coder_count,
                            const uint8_t *input, size_t input_size,
                            uint8_t *output, size_t output_size,
                            size_t memory_limit);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_LZMA_H */
