#!/usr/bin/env python3
"""Make a clang-compatible copy of ESP-IDF's compile_commands.json for clang-tidy.

ESP-IDF compiles with xtensa-esp32-elf-gcc, whose database contains GCC-only flags that
clang rejects. This drops them, switches the target to 32-bit (so int/pointer sizes match
the ESP32), and keeps only the project's own sources (firmware/main).

Usage: clang_tidy_db.py <build_dir> <out_dir>
"""
import json
import pathlib
import shlex
import subprocess
import sys

GCC_ONLY_PREFIXES = (
    "-mlongcalls", "-mdisable-hardware-atomics", "-fstrict-volatile-bitfields",
    "-fno-tree-switch-conversion", "-fno-shrink-wrap", "-mtext-section-literals",
    "-specs=", "-fno-jump-tables", "-Wno-old-style-declaration", "-fzero-init-padding-bits",
    "-fno-malloc-dce", "-mfix-esp32-psram-cache-issue", "-fmacro-prefix-map", "-fdiagnostics-color",
)


def toolchain_includes(gcc: str) -> list[str]:
    """Return -isystem flags for the Xtensa toolchain's C library (newlib) headers.

    Only newlib is borrowed: compiler headers such as stddef.h come from clang itself, because
    GCC's versions use GCC-only types (e.g. __float128) that clang rejects.
    """
    sysroot = subprocess.check_output([gcc, "-print-sysroot"], text=True).strip()
    return ["-isystem", f"{sysroot}/include"]


def main() -> None:
    build, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    entries = json.loads((build / "compile_commands.json").read_text())
    result = []
    for e in entries:
        if "/firmware/main/" not in e["file"]:
            continue
        args = e.get("arguments") or shlex.split(e["command"])
        gcc, args = args[0], args[1:]
        # Drop GCC-only flags and the @response file (toolchain/cflags: more GCC-only flags).
        args = [a for a in args if not a.startswith(GCC_ONLY_PREFIXES) and not a.startswith("@")]
        args = (["clang", "--target=i686-unknown-none-elf", "-Wno-unknown-warning-option",
                 "-Wno-unknown-attributes", "-D__XTENSA__=1"]
                + toolchain_includes(gcc) + args)
        result.append({"directory": e["directory"], "file": e["file"], "arguments": args})
    out.mkdir(parents=True, exist_ok=True)
    (out / "compile_commands.json").write_text(json.dumps(result, indent=1))
    print(f"{len(result)} entries -> {out / 'compile_commands.json'}")


if __name__ == "__main__":
    main()
