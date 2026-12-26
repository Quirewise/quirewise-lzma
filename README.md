# Quirewise LZMA

A standalone **XZ / 7z / LZMA decoder** in ISO C11.

Eighth package in the [Quirewise](https://github.com/Quirewise) codec family.
Its only dependency is the sibling
[`quirewise-deflate`](https://github.com/Quirewise/quirewise-deflate), because a
7z coder chain may end in a DEFLATE coder.

## Scope

| Feature | Status |
|---|---|
| XZ stream decode (LZMA2, CRC-64 and SHA-256 integrity) | yes |
| XZ prefix decode (stop when the output fills) | yes |
| XZ BCJ filters (x86, ARM, ARMThumb, PowerPC, SPARC, IA64) | yes |
| 7z coder chains: copy, delta, BCJ, LZMA1, LZMA2, DEFLATE | yes |
| Raw LZMA1/LZMA2 with properties parsing | yes |
| Memory limit enforcement on decoder allocations | yes |
| Encoding | not provided |
| Encrypted archives, multi-stream XZ concatenation | not supported |

## API

```c
#include "quirewise/lzma/lzma.h"

qwlzma_inflate_xz(stream, stream_size, out, out_size, 64u << 20);

QwLzma7zCoder coders[1] = {
    { QWLZMA_7Z_LZMA1_METHOD, properties, properties_size }
};
qwlzma_inflate_7z_chain(coders, 1, data, data_size, out, out_size, limit);
```

The ABI is versioned through `QUIREWISE_LZMA_ABI_VERSION` /
`qwlzma_abi_version()`.

## Build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DQUIREWISE_DEFLATE_SOURCE_DIR=../quirewise-deflate
cmake --build build
ctest --test-dir build --output-on-failure
```

## Command line tool

```sh
lzmacmd decode archive.xz out.bin --size 4440
lzmacmd decode archive.xz head.bin --size 16 --prefix
lzmacmd --version
```

Exit codes: `0` ok, `2` usage, `4` format, `5` io, `6` resource.

## Tests

| Suite | What it proves |
|---|---|
| `quirewise_lzma_xz_test` | reference XZ streams (normal, empty, damaged, crafted CRC cases) decode exactly; prefix mode stops where asked |
| `quirewise_lzma_7z_test` | LZMA1, LZMA2, and delta+LZMA2 coder chains decode their reference payloads |
| `quirewise_lzma_fuzz_smoke` | truncations and mutations never crash |
| `quirewise_lzma_tool` | the CLI decodes our fixture and a Python `lzma`-generated stream, and rejects garbage |

## Licence

Apache-2.0. See [LICENSE](LICENSE) and [SECURITY.md](SECURITY.md).
