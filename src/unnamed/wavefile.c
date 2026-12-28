/* Reads a WAV file in memory into a sample of a bank. Original name unknown; names are ours. */

#include <string.h>
#include <mmreg.h>
#include <soundsys.h>
#include <wavefile.h>

/* The chunk names as they are read from memory. */
#define WAVE_CHUNK_FORMAT 0x20746d66
#define WAVE_CHUNK_DATA 0x61746164

typedef struct
{
	int name;
	int size;
} WAVE_CHUNK;

void read_wave_format(WAVE_CHUNK *chunk);
void read_wave_data(WAVE_CHUNK *chunk, int is_3d, int has_effects);

WAVEFORMATEX *wave_format = 0;
int wave_data_size = 0;

SOUND_SAMPLE *wave_sample;
IDirectSound3DBuffer8 **wave_sample_buffer_3d;

// FUNCTION: 0x474b00
void load_sample_wave(char *wave, int size, SOUND_SAMPLE *sample)
{
	char *position;

	wave_sample = sample;
	wave_sample_buffer_3d = &sample->buffer_3d;
	wave_format = 0;
	position = wave + 12;

	while (position - wave < size)
	{
		WAVE_CHUNK *chunk = (WAVE_CHUNK *)position;

		switch (chunk->name)
		{
			case WAVE_CHUNK_FORMAT:
				read_wave_format(chunk);
				position += chunk->size + sizeof(WAVE_CHUNK);
				break;
			case WAVE_CHUNK_DATA:
				read_wave_data(chunk, sample->flags & SOUND_SAMPLE_3D, sample->flags & SOUND_SAMPLE_EFFECTS);
				position += chunk->size + sizeof(WAVE_CHUNK);
				break;
			default:
				position += chunk->size + sizeof(WAVE_CHUNK);
				break;
		}
	}

	sample->default_frequency = wave_format->nSamplesPerSec;
	sample->data_size = wave_data_size;
}

// FUNCTION: 0x474ba0
void read_wave_format(WAVE_CHUNK *chunk)
{
	wave_format = (WAVEFORMATEX *)(chunk + 1);
}

// FUNCTION: 0x474bb0
void read_wave_data(WAVE_CHUNK *chunk, int is_3d, int has_effects)
{
	void *data;

	wave_sample->buffer = create_sound_buffer(chunk->size, wave_format, is_3d, has_effects);
	data = lock_sound_buffer(wave_sample->buffer);
	memcpy(data, chunk + 1, chunk->size);
	unlock_sound_buffer(wave_sample->buffer, data, chunk->size);
	wave_data_size = chunk->size;
}
