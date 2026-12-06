/**
 * @file dr_flac.c
 * @brief Compiles the header-only dr_flac implementation once, for the whole firmware.
 *
 * dr_flac.h is vendored unmodified from https://github.com/mackron/dr_libs (public domain or
 * MIT-0; licence text at the end of the header). Other files include it for declarations only.
 *
 * - DR_FLAC_NO_STDIO: no file I/O; we decode from memory (SD reads will go through callbacks).
 * - DR_FLAC_NO_OGG: only native .flac files, not FLAC-in-Ogg.
 */
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#include "dr_flac.h"
