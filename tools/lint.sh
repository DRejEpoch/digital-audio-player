#!/usr/bin/env bash
# Static analysis: clang-format check + clang-tidy (rules in /.clang-format, /.clang-tidy).
# Builds the firmware first if needed, since clang-tidy reads the build's compile database.
#
# Usage: tools/lint.sh [file.c ...]   default: every source in firmware/main
set -euo pipefail
cd "$(dirname "$0")/.."

# shellcheck disable=SC1090
. ~/esp/esp-idf/export.sh >/dev/null
if [[ ! -f firmware/build/compile_commands.json ]]; then
    (cd firmware && idf.py build >/dev/null)
fi
python3 tools/clang_tidy_db.py firmware/build firmware/build/clang-tidy >/dev/null

tools/format.sh --check

if [[ $# -gt 0 ]]; then
    files=("$@")
else
    mapfile -t files < <(find firmware/main -name '*.c' | sort)
fi
status=0
for f in "${files[@]}"; do
    clang-tidy -p firmware/build/clang-tidy --quiet --warnings-as-errors='*' "$f" 2>/dev/null || status=1
done
if [[ $status -eq 0 ]]; then
    echo "clang-tidy: ${#files[@]} files OK"
fi
exit $status
