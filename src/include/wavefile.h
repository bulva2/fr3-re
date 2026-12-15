/* Reading WAV files into samples (src/unnamed/wavefile.c). Names are ours. */
#ifndef WAVEFILE_H
#define WAVEFILE_H

#include <sndbank.h>

extern void load_sample_wave(char *wave, int size, SOUND_SAMPLE *sample);

#endif
