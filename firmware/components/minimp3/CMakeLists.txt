# Vendored third-party decoder: lieff/minimp3 (CC0, see LICENSE), header-only.
# minimp3.c compiles the implementation once; everything else includes minimp3.h.
idf_component_register(SRCS "minimp3.c" INCLUDE_DIRS ".")
# Don't fail the build on its warnings, and optimise it hard: it's the hot path.
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-unused-function -Wno-maybe-uninitialized)
