/* Object 158 (0x474430-0x474aff), between soundsys.c and the WAV reader: the sound banks and the handles that name a
   bank or a sound in one. The stamp in a handle tells whether the bank it was made for is still there. Original file
   name unknown; all names are ours. */

#include <string.h>
#include <safemem.h>
#include <sndbank.h>

#define MAX_SOUND_BANKS 64

typedef struct
{
	SOUND_SAMPLE *samples;
	unsigned int count;
	unsigned int size;
	unsigned int stamp;
} SAMPLE_BANK;

typedef struct
{
	SOUND_SPEECH *speeches;
	unsigned int count;
	unsigned int size;
	unsigned int stamp;
} SPEECH_BANK;

typedef struct
{
	SOUND_MUSIC *music;
	unsigned int count;
	unsigned int size;
	unsigned int stamp;
} MUSIC_BANK;

extern MEMORY_POOL sound_system_memory_pool;

static unsigned int sample_bank_stamp = 0;
static unsigned int speech_bank_stamp = 0;
static unsigned int music_bank_stamp = 0;

const SOUND_BANK invalid_sound_bank = { SOUND_BANK_TYPE_INVALID };
const SOUND_ID invalid_sound_id = { SOUND_BANK_TYPE_INVALID };

static SAMPLE_BANK sound_system_sample_banks[MAX_SOUND_BANKS];
static SPEECH_BANK sound_system_speech_banks[MAX_SOUND_BANKS];
static MUSIC_BANK sound_system_music_banks[MAX_SOUND_BANKS];
static unsigned int sample_banks_count;
static unsigned int speech_banks_count;
static unsigned int music_banks_count;

// FUNCTION: 0x474430
SOUND_BANK create_sample_bank(int number_of_samples)
{
	SOUND_BANK bank;
	SOUND_ID sound;

	sound_system_sample_banks[sample_banks_count].size = number_of_samples;
	sound_system_sample_banks[sample_banks_count].samples = safe_malloc_aligned_memory(sound_system_memory_pool, number_of_samples * sizeof(SOUND_SAMPLE), 0);
	sound_system_sample_banks[sample_banks_count].count = 0;
	sound_system_sample_banks[sample_banks_count].stamp = sample_bank_stamp;
	bank.type = SOUND_BANK_TYPE_SAMPLE;
	bank.stamp = sample_bank_stamp;
	sample_banks_count++;
	bank.index = sample_banks_count - 1;
	sound.stamp = -1;
	if (++sample_bank_stamp >= sound.stamp)
		sample_bank_stamp = 0;
	return bank;
}

// FUNCTION: 0x4744f0
SOUND_BANK create_speech_bank(int number_of_speeches)
{
	SOUND_BANK bank;
	SOUND_ID sound;

	sound_system_speech_banks[speech_banks_count].size = number_of_speeches;
	sound_system_speech_banks[speech_banks_count].speeches = safe_malloc_aligned_memory(sound_system_memory_pool, number_of_speeches * sizeof(SOUND_SPEECH), 0);
	sound_system_speech_banks[speech_banks_count].count = 0;
	sound_system_speech_banks[speech_banks_count].stamp = speech_bank_stamp;
	bank.type = SOUND_BANK_TYPE_SPEECH;
	bank.stamp = speech_bank_stamp;
	speech_banks_count++;
	bank.index = speech_banks_count - 1;
	sound.stamp = -1;
	if (++speech_bank_stamp >= sound.stamp)
		speech_bank_stamp = 0;
	return bank;
}

// FUNCTION: 0x4745c0
SOUND_BANK create_music_bank(int number_of_tracks)
{
	SOUND_BANK bank;
	SOUND_ID sound;

	sound_system_music_banks[music_banks_count].size = number_of_tracks;
	sound_system_music_banks[music_banks_count].music = safe_malloc_aligned_memory(sound_system_memory_pool, number_of_tracks * sizeof(SOUND_MUSIC), 0);
	sound_system_music_banks[music_banks_count].count = 0;
	sound_system_music_banks[music_banks_count].stamp = music_bank_stamp;
	bank.type = SOUND_BANK_TYPE_MUSIC;
	bank.stamp = music_bank_stamp;
	music_banks_count++;
	bank.index = music_banks_count - 1;
	sound.stamp = -1;
	if (++music_bank_stamp >= sound.stamp)
		music_bank_stamp = 0;
	return bank;
}

// FUNCTION: 0x474680
SOUND_SAMPLE *add_sample_to_bank(SOUND_BANK bank)
{
	SOUND_SAMPLE *sample = &sound_system_sample_banks[bank.index].samples[sound_system_sample_banks[bank.index].count++];

	memset(sample, 0, sizeof(SOUND_SAMPLE));
	return sample;
}

// FUNCTION: 0x4746c0
SOUND_SPEECH *add_speech_to_bank(SOUND_BANK bank)
{
	SOUND_SPEECH *speech = &sound_system_speech_banks[bank.index].speeches[sound_system_speech_banks[bank.index].count++];

	memset(speech, 0, sizeof(SOUND_SPEECH));
	return speech;
}

// FUNCTION: 0x474710
SOUND_MUSIC *add_music_to_bank(SOUND_BANK bank)
{
	SOUND_MUSIC *music = &sound_system_music_banks[bank.index].music[sound_system_music_banks[bank.index].count++];

	memset(music, 0, sizeof(SOUND_MUSIC));
	return music;
}

// FUNCTION: 0x474750
SOUND_SAMPLE *get_bank_samples(SOUND_BANK bank, int *count)
{
	if (bank.index >= sample_banks_count)
		return 0;
	*count = sound_system_sample_banks[bank.index].count;
	return sound_system_sample_banks[bank.index].samples;
}

// FUNCTION: 0x474780
SOUND_SPEECH *get_bank_speeches(SOUND_BANK bank, int *count)
{
	if (bank.index >= speech_banks_count)
		return 0;
	*count = sound_system_speech_banks[bank.index].count;
	return sound_system_speech_banks[bank.index].speeches;
}

// FUNCTION: 0x4747b0
SOUND_MUSIC *get_bank_music(SOUND_BANK bank, int *count)
{
	if (bank.index >= music_banks_count)
		return 0;
	*count = sound_system_music_banks[bank.index].count;
	return sound_system_music_banks[bank.index].music;
}

// FUNCTION: 0x4747e0
SOUND_SAMPLE *get_sample(SOUND_ID sound)
{
	return &sound_system_sample_banks[sound.bank].samples[sound.index];
}

// FUNCTION: 0x474810
SOUND_SPEECH *get_speech(SOUND_ID sound)
{
	return &sound_system_speech_banks[sound.bank].speeches[sound.index];
}

// FUNCTION: 0x474850
SOUND_MUSIC *get_music(SOUND_ID sound)
{
	return &sound_system_music_banks[sound.bank].music[sound.index];
}

// FUNCTION: 0x474880
int get_sound_bank_valid(SOUND_BANK bank)
{
	return memcmp(&bank, &invalid_sound_bank, sizeof(SOUND_BANK)) != 0;
}

// FUNCTION: 0x4748c0
int get_sound_id_valid(SOUND_ID sound)
{
	if (memcmp(&sound, &invalid_sound_id, sizeof(SOUND_ID)) == 0)
		return 0;
	switch (sound.type)
	{
		case SOUND_BANK_TYPE_SAMPLE:
			if (sound.bank >= sample_banks_count)
				return 0;
			if (sound.index >= sound_system_sample_banks[sound.bank].count)
				return 0;
			return 1;
		case SOUND_BANK_TYPE_SPEECH:
			if (sound.bank >= speech_banks_count)
				return 0;
			if (sound.index >= sound_system_speech_banks[sound.bank].count)
				return 0;
			return 1;
		case SOUND_BANK_TYPE_MUSIC:
			if (sound.bank >= music_banks_count)
				return 0;
			if (sound.index >= sound_system_music_banks[sound.bank].count)
				return 0;
			return 1;
	}
	return 0;
}

// FUNCTION: 0x474970
int get_sound_id_current(SOUND_ID sound)
{
	switch (sound.type)
	{
		case SOUND_BANK_TYPE_SAMPLE:
			if (sound.stamp == sound_system_sample_banks[sound.bank].stamp)
				return 1;
			else
				return 0;
		case SOUND_BANK_TYPE_SPEECH:
			if (sound.stamp == sound_system_speech_banks[sound.bank].stamp)
				return 1;
			else
				return 0;
		case SOUND_BANK_TYPE_MUSIC:
			if (sound.stamp == sound_system_music_banks[sound.bank].stamp)
				return 1;
			else
				return 0;
	}
	return 0;
}

// FUNCTION: 0x4749c0
void destroy_sample_banks(void)
{
	unsigned int bank;

	for (bank = 0; bank < sample_banks_count; bank++)
	{
		unsigned int sample;

		for (sample = 0; sample < sound_system_sample_banks[bank].count; sample++)
		{
			if (sound_system_sample_banks[bank].samples[sample].buffer)
			{
				sound_system_sample_banks[bank].samples[sample].buffer->lpVtbl->Release(sound_system_sample_banks[bank].samples[sample].buffer);
				sound_system_sample_banks[bank].samples[sample].buffer = 0;
			}
			if (sound_system_sample_banks[bank].samples[sample].buffer_3d)
			{
				sound_system_sample_banks[bank].samples[sample].buffer_3d->lpVtbl->Release(sound_system_sample_banks[bank].samples[sample].buffer_3d);
				sound_system_sample_banks[bank].samples[sample].buffer_3d = 0;
			}
		}
		safe_free(sound_system_memory_pool, sound_system_sample_banks[bank].samples);
	}
	sample_banks_count = 0;
}

// FUNCTION: 0x474a80
void destroy_speech_banks(void)
{
	unsigned int bank;

	for (bank = 0; bank < speech_banks_count; bank++)
		safe_free(sound_system_memory_pool, sound_system_speech_banks[bank].speeches);
	speech_banks_count = 0;
}

// FUNCTION: 0x474ac0
void destroy_music_banks(void)
{
	unsigned int bank;

	/* Bug in the original: counts the sample banks. */
	for (bank = 0; bank < sample_banks_count; bank++)
		safe_free(sound_system_memory_pool, sound_system_music_banks[bank].music);
	music_banks_count = 0;
}
