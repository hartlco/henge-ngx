#pragma once
#include <stdint.h>

/* State: 0 absent, 1 idle, 2 guest recording. The token is local to a
   single tap and is revoked on stop, backgrounding or VM detach. */
int hv_audio_mic_state(void);
uint64_t hv_audio_mic_begin(void);
void hv_audio_mic_end(uint64_t token);
void hv_audio_mic_samples(uint64_t token, const float *pcm, unsigned frames, double hz);
