#include "decoder.h"

// Order matters only if two probes could both match; FLAC's "fLaC" magic is
// unambiguous, while the MP3 probe is looser, so FLAC goes first.
static const decoder_t *const s_decoders[] = {
    &decoder_flac,
    &decoder_mp3,
};

const decoder_t *decoder_find(const uint8_t *data, size_t len)
{
    for (size_t i = 0; i < sizeof(s_decoders) / sizeof(s_decoders[0]); i++) {
        if (s_decoders[i]->probe(data, len)) return s_decoders[i];
    }
    return NULL;
}
