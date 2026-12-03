// Single translation unit holding the dr_flac implementation.
// No stdio: we decode from memory now (and will feed SD reads via callbacks later).
// No Ogg: we only play native .flac files.
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#include "dr_flac.h"
