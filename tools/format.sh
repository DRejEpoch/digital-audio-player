#!/usr/bin/env bash
# Format the project's C sources with clang-format (rules in /.clang-format).
# Vendored decoders under firmware/components/ are excluded.
#
# Usage: tools/format.sh           reformat in place
#        tools/format.sh --check   report files that need formatting; exit 1 if any
set -euo pipefail
cd "$(dirname "$0")/.."

mapfile -t files < <(find firmware/main -name '*.[ch]' | sort)

if [[ "${1:-}" == "--check" ]]; then
    clang-format --dry-run --Werror "${files[@]}"
    echo "format: ${#files[@]} files OK"
else
    clang-format -i "${files[@]}"
    echo "format: ${#files[@]} files formatted"
fi
