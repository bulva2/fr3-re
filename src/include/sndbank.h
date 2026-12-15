/* Sound banks: handles of banks and of the sounds in them, for samples, speech and music (src/unnamed/sndbank.c).
   Names are ours. */
#ifndef SNDBANK_H
#define SNDBANK_H

#include <dsound.h>

#define SOUND_NAME_LENGTH 64
#define SOUND_FILENAME_LENGTH 256

enum SOUND_BANK_TYPES
{
	SOUND_BANK_TYPE_SAMPLE,
	SOUND_BANK_TYPE_SPEECH,
	SOUND_BANK_TYPE_MUSIC,
	SOUND_BANK_TYPE_INVALID = 15
};

/* A bank. The stamp tells a bank from an earlier one with the same index. */
typedef struct
{
	unsigned int type : 4;
	unsigned int stamp : 8;
	unsigned int index : 20;
} SOUND_BANK;

/* A sound in a bank. */
typedef struct
{
	unsigned int type : 4;
	unsigned int stamp : 4;
	unsigned int bank : 10;
	unsigned int index : 10;
	unsigned int unused : 4;
} SOUND_ID;

enum SOUND_SAMPLE_FLAGS
{
	SOUND_SAMPLE_LOOPING = 1,
	SOUND_SAMPLE_3D = 2,
	SOUND_SAMPLE_EFFECTS = 4
};

/* A sample in a bank, and an instance of one in a sound group. */
typedef struct SOUND_SAMPLE_STRUCT
{
	IDirectSoundBuffer8 *buffer;
	IDirectSound3DBuffer8 *buffer_3d;
	char name[SOUND_NAME_LENGTH];
	int field_48;
	int flags;
	int data_size;
	int state;
	int file_offset;
	int file_size;
	void *user_data;
	int effects;
	unsigned int frequency;
	unsigned int output_frequency;
	unsigned int default_frequency;
	unsigned int current_frequency;
	float priority;
	float volume;
	float pan;
	float current_pan;
	float output_volume;
	float output_pan;
	float current_volume;
	struct SOUND_GROUP_STRUCT *group;
	struct SOUND_SAMPLE_STRUCT *prev;
	struct SOUND_SAMPLE_STRUCT *next;
} SOUND_SAMPLE;

typedef struct
{
	char name[SOUND_NAME_LENGTH];
	char filename[SOUND_FILENAME_LENGTH];
	int loaded;
	struct AUDIO_STREAM_SEGMENT_STRUCT *segment;
} SOUND_SPEECH;

typedef struct
{
	char name[SOUND_NAME_LENGTH];
	char filename[SOUND_FILENAME_LENGTH];
} SOUND_MUSIC;

extern const SOUND_BANK invalid_sound_bank;
extern const SOUND_ID invalid_sound_id;

extern SOUND_BANK create_sample_bank(int number_of_samples);
extern SOUND_BANK create_speech_bank(int number_of_speeches);
extern SOUND_BANK create_music_bank(int number_of_tracks);
extern SOUND_SAMPLE *add_sample_to_bank(SOUND_BANK bank);
extern SOUND_SPEECH *add_speech_to_bank(SOUND_BANK bank);
extern SOUND_MUSIC *add_music_to_bank(SOUND_BANK bank);
extern SOUND_SAMPLE *get_bank_samples(SOUND_BANK bank, int *count);
extern SOUND_SPEECH *get_bank_speeches(SOUND_BANK bank, int *count);
extern SOUND_MUSIC *get_bank_music(SOUND_BANK bank, int *count);
extern SOUND_SAMPLE *get_sample(SOUND_ID sound);
extern SOUND_SPEECH *get_speech(SOUND_ID sound);
extern SOUND_MUSIC *get_music(SOUND_ID sound);
extern int get_sound_bank_valid(SOUND_BANK bank);
extern int get_sound_id_valid(SOUND_ID sound);
extern int get_sound_id_current(SOUND_ID sound);
extern void destroy_sample_banks(void);
extern void destroy_speech_banks(void);
extern void destroy_music_banks(void);

#endif
