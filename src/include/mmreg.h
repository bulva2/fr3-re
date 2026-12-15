/* The part of mmreg.h that is used: the format of a wave (the SDK's header isn't in the repository). */
#ifndef MMREG_H
#define MMREG_H

#include <windows.h>

#define WAVE_FORMAT_PCM 1

#pragma pack(push, 1)
typedef struct
{
	WORD wFormatTag;
	WORD nChannels;
	DWORD nSamplesPerSec;
	DWORD nAvgBytesPerSec;
	WORD nBlockAlign;
	WORD wBitsPerSample;
	WORD cbSize;
} WAVEFORMATEX;
#pragma pack(pop)

#endif
