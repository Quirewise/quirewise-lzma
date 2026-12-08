# Test data provenance

Fixtures for `quirewise_lzma_fuzz_smoke` and `quirewise_lzma_tool`. Test inputs
only; nothing here is installed, exported or shipped in the release packages.

## `lzma/sample.txt`, `lzma/sample.xz`

A synthetic text payload (120 repetitions of one line, 4,440 bytes) and the
same payload compressed as XZ with Python's reference `lzma` module (preset 6).
The fixture proves that a stream produced by the reference implementation
decodes through this package, and the CLI test additionally decodes a second
`lzma`-generated stream at runtime.
