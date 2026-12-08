# Changelog

All notable changes to this project are documented here. The format follows
Keep a Changelog and the project adheres to Semantic Versioning.

## [Unreleased]

## [0.9.0] - 2025-12-08

First release as a standalone repository; extracted from `quirewise-base`.

### Added

- Public C API in the `qwlzma_` namespace: XZ full and prefix decode, 7z coder
  chain decode, the coder method ids and `QwLzma7zCoder`.
- CMake package config that declares `find_dependency(QuirewiseDeflate)`.
- `lzmacmd` command line tool.
- Robustness suite over truncations and mutations.
- CLI test that decodes both our fixture and a Python `lzma`-generated stream.

### Changed

- The XZ/7z/LZMA implementation now lives here; `quirewise-base` keeps the
  historical `qwbase_compression_inflate_xz*` and `..._7z_chain` entry points as
  a thin compatibility bridge.
- `QwBaseCompression7zCoder` keeps its layout in the base header; the new
  `QwLzma7zCoder` is the native type.
