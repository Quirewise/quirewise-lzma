# Using quirewise-lzma

## Add it to a CMake project

```cmake
find_package(QuirewiseLzma 0.9 CONFIG REQUIRED)
target_link_libraries(my_tool PRIVATE Quirewise::Lzma)
```

`Quirewise::Lzma` carries `Quirewise::Deflate` transitively.

## Decode an XZ stream

```c
#include "quirewise/lzma/lzma.h"

if (!qwlzma_inflate_xz(stream, stream_size, out, out_size, memory_limit)) {
    return 0;               /* malformed, truncated, or over the memory limit */
}
```

`out_size` must be the exact uncompressed size. Use
`qwlzma_inflate_xz_prefix` when a container asks only for the first N bytes.

## Decode a 7z coder chain

```c
QwLzma7zCoder coders[2] = {
    { QWLZMA_7Z_LZMA2_METHOD, lzma2_properties, sizeof(lzma2_properties) },
    { QWLZMA_7Z_DELTA_METHOD, delta_properties, sizeof(delta_properties) }
};
if (!qwlzma_inflate_7z_chain(coders, 2, in, in_size, out, out_size, limit)) {
    return 0;
}
```

The chain is in header order (the last coder decodes first). Only one
compression coder (LZMA1, LZMA2 or DEFLATE) is allowed, followed by up to
three filters; copy-only chains are accepted.

## Memory limits

`memory_limit` caps decoder-owned allocations (LZMA dictionaries are the large
one). Pass a value derived from your own budget; a stream that needs more
returns 0 instead of allocating.
