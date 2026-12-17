#!/usr/bin/env python3
"""Make a clang-compatible copy of ESP-IDF's compile_commands.json, for clangd and clang-tidy.

ESP-IDF compiles with xtensa-esp32-elf-gcc and writes build/compile_commands.json, but that
database contains GCC-only flags that clang rejects. This copy drops them, adds the
toolchain's C library headers, and targets a 32-bit CPU so int/pointer sizes match the ESP32.

Every C/C++ file in the build is kept (project, vendored decoders and ESP-IDF itself), so
clangd can navigate into ESP-IDF and FreeRTOS sources. The build runs this automatically
(see firmware/CMakeLists.txt); tools/lint.sh runs it too.

Usage: clang_compile_db.py <build_dir> <out_dir>
"""
import json
import pathlib
import shlex
import subprocess
import sys

# Flags the Xtensa GCC accepts but clang doesn't.
GCC_ONLY_PREFIXES = (
    "-mlongcalls", "-mdisable-hardware-atomics", "-fstrict-volatile-bitfields",
    "-fno-tree-switch-conversion", "-fno-shrink-wrap", "-mtext-section-literals",
    "-specs=", "-fno-jump-tables", "-Wno-old-style-declaration", "-fzero-init-padding-bits",
    "-fno-malloc-dce", "-mfix-esp32-psram-cache-issue", "-fmacro-prefix-map", "-fdiagnostics-color",
)

CLANG_FLAGS = [
    "--target=i686-unknown-none-elf",  # 32-bit, like the ESP32 (clang may lack an Xtensa target)
    "-Wno-unknown-warning-option",
    "-Wno-unknown-attributes",
    "-D__XTENSA__=1",
]


def toolchain_includes(gcc: str, cache: dict[str, list[str]]) -> list[str]:
    """Return -isystem flags for the Xtensa toolchain's C library (newlib) headers.

    Only newlib is borrowed: compiler headers such as stddef.h come from clang itself, because
    GCC's versions use GCC-only types (e.g. __float128) that clang rejects.
    """
    if gcc not in cache:
        sysroot = subprocess.check_output([gcc, "-print-sysroot"], text=True).strip()
        cache[gcc] = ["-isystem", f"{sysroot}/include"]
    return cache[gcc]


def main() -> None:
    build, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
    entries = json.loads((build / "compile_commands.json").read_text())
    includes_cache: dict[str, list[str]] = {}
    result = []
    for e in entries:
        source = e["file"]
        if source.endswith(".c"):
            clang = "clang"
        elif source.endswith((".cpp", ".cc")):
            clang = "clang++"
        else:
            continue  # assembly etc.
        args = e.get("arguments") or shlex.split(e["command"])
        gcc, args = args[0], args[1:]
        # Drop GCC-only flags and the @response file (toolchain/cflags: more GCC-only flags).
        args = [a for a in args if not a.startswith(GCC_ONLY_PREFIXES) and not a.startswith("@")]
        args = [clang] + CLANG_FLAGS + toolchain_includes(gcc, includes_cache) + args
        result.append({"directory": e["directory"], "file": source, "arguments": args})

    out.mkdir(parents=True, exist_ok=True)
    target = out / "compile_commands.json"
    text = json.dumps(result, indent=1)
    # Only rewrite on change, so clangd doesn't re-index after every no-op build.
    if not target.exists() or target.read_text() != text:
        target.write_text(text)
    print(f"clang compile database: {len(result)} files -> {target}")


if __name__ == "__main__":
    main()
