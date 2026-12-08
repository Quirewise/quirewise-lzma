#!/usr/bin/env python3
"""End-to-end checks for the lzmacmd command line tool."""

from __future__ import annotations

import lzma
import subprocess
import sys
import tempfile
from pathlib import Path

failures = 0


def check(condition: bool, message: str) -> None:
    global failures
    if not condition:
        print(f"FAIL: {message}", file=sys.stderr)
        failures += 1


def run(tool: Path, *args: str) -> subprocess.CompletedProcess[bytes]:
    return subprocess.run([str(tool), *args], capture_output=True, check=False)


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: lzma_tool_test.py <lzmacmd> <data-dir>", file=sys.stderr)
        return 2
    tool = Path(sys.argv[1])
    data_dir = Path(sys.argv[2])

    version = run(tool, "--version")
    check(version.returncode == 0, "version exits 0")
    check(b"lzmacmd" in version.stdout, "version mentions the tool")
    check(run(tool).returncode == 2, "no arguments exit 2")

    with tempfile.TemporaryDirectory(prefix="lzma-tool-") as temp:
        work = Path(temp)
        source = data_dir / "sample.xz"
        expected = data_dir / "sample.txt"
        if not source.is_file() or not expected.is_file():
            check(False, "fixtures present")
        else:
            payload = expected.read_bytes()
            decoded = work / "sample.out"
            result = run(tool, "decode", str(source), str(decoded),
                         "--size", str(len(payload)))
            check(result.returncode == 0, "decode exits 0")
            if result.returncode == 0:
                check(decoded.read_bytes() == payload,
                      "decoded bytes match the reference")

            prefix = work / "prefix.out"
            result = run(tool, "decode", str(source), str(prefix),
                         "--size", "16", "--prefix")
            check(result.returncode == 0, "prefix decode exits 0")
            if result.returncode == 0:
                check(prefix.read_bytes() == payload[:16],
                      "prefix decode returns the first bytes")

            check(
                run(tool, "decode", str(source), str(work / "wrong"),
                    "--size", "7").returncode == 4,
                "wrong exact size exits 4",
            )

            # A stream produced by Python's lzma module must decode.
            generated = work / "generated.xz"
            generated.write_bytes(lzma.compress(payload, preset=6))
            result = run(tool, "decode", str(generated), str(work / "gen.out"),
                         "--size", str(len(payload)))
            check(result.returncode == 0, "reference xz decodes")
            if result.returncode == 0:
                check((work / "gen.out").read_bytes() == payload,
                      "reference xz content matches")

        bogus = work / "bogus.xz"
        bogus.write_bytes(b"not an xz stream")
        check(run(tool, "decode", str(bogus), str(work / "x"),
                  "--size", "16").returncode == 4,
              "malformed input exits 4")

    if failures:
        print(f"{failures} lzma tool check(s) failed", file=sys.stderr)
        return 1
    print("lzma tool checks passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
