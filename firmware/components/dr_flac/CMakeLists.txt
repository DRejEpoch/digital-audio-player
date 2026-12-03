# Vendored third-party decoder: mackron/dr_libs dr_flac.h (public domain / MIT-0,
# licence text at the end of the header), single-file.
# dr_flac.c compiles the implementation once; everything else includes dr_flac.h.
idf_component_register(SRCS "dr_flac.c" INCLUDE_DIRS ".")
# Don't fail the build on its warnings, and optimise it hard: it's the hot path.
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-unused-function -Wno-maybe-uninitialized -Wno-unused-variable)
