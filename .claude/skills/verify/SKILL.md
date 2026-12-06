---
name: verify
description: Check firmware changes before reporting them done or committing: format, lint (clang-tidy) and build. Use after any edit to firmware/main, CMake files or sdkconfig.defaults.
---

# Verify firmware changes

Run from the repo root, in this order, and fix everything before reporting done:

```sh
tools/format.sh                      # apply formatting (vendored code is excluded)
. ~/esp/esp-idf/export.sh >/dev/null 2>&1 && (cd firmware && idf.py build 2>&1 | grep -E 'error|warning:|binary size|build complete')
tools/lint.sh 2>&1 | grep -vE '^\* |Activating|Setting IDF'   # clang-format check + clang-tidy
```

- The build must show **no warnings**, and the app must fit the 3 MB slot (`binary size` line).
- `tools/lint.sh` fails on any clang-tidy warning. Fix the code; suppress only for a real false
  positive, with a reason: `// NOLINT(check-name): why`.
- If `sdkconfig.defaults` changed, delete `firmware/sdkconfig` before building so it's re-applied.
- Check new or changed files follow the Documentation rules in `.claude/CLAUDE.md`.
- Behaviour changes also need a run on hardware: the `flash-and-monitor` skill.
