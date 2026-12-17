#!/usr/bin/env bash
# Static analysis: clang-format check + clang-tidy (rules in /.clang-format, /.clang-tidy).
# Builds the firmware first if needed, since clang-tidy reads the build's compile database.
#
# Usage: tools/lint.sh [file.c ...]   default: every firmware/main source the current target
#        builds (audio_sink_dac.c only on the original ESP32; `idf.py set-target` switches).
set -euo pipefail
cd "$(dirname "$0")/.."

# shellcheck disable=SC1090
. ~/esp/esp-idf/export.sh >/dev/null
if [[ ! -f firmware/build/compile_commands.json ]]; then
    (cd firmware && idf.py build >/dev/null)
fi
python3 tools/clang_compile_db.py firmware/build firmware/build/clangd >/dev/null

tools/format.sh --check

if [[ $# -gt 0 ]]; then
    files=("$@")
else
    # Sources in firmware/main that the compile database has, i.e. the target builds them.
    mapfile -t files < <(python3 -c '
import json, os
main = os.path.realpath("firmware/main") + os.sep
db = json.load(open("firmware/build/clangd/compile_commands.json"))
for f in sorted({os.path.realpath(e["file"]) for e in db}):
    if f.startswith(main):
        print(os.path.relpath(f))
')
    skipped=$(comm -23 <(find firmware/main -name '*.c' | sort) <(printf '%s\n' "${files[@]}"))
    if [[ -n $skipped ]]; then
        echo "clang-tidy: skipped, not built for this target: $(echo "$skipped" | xargs)"
    fi
fi
status=0
for f in "${files[@]}"; do
    clang-tidy -p firmware/build/clangd --quiet --warnings-as-errors='*' "$f" 2>/dev/null || status=1
done
if [[ $status -eq 0 ]]; then
    echo "clang-tidy: ${#files[@]} files OK"
fi
exit $status
