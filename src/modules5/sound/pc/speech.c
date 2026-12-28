/* \modules5\sound\pc\speech.c: the speech. Banks of WAV files, listed in a .vpc file and streamed by a_stream.c. */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <files.h>
#include <debug.h>
#include <winmain.h>
#include <soundsys.h>
#include <sndbank.h>
#include <a_stream.h>

typedef struct
{
	char name[SOUND_NAME_LENGTH];
	char filename[SOUND_NAME_LENGTH];
} SPEECH_BANK_FILE_ENTRY;

void deinitialise_speech_system(void);
void set_speech_system_active(int active);
int get_speech_system_active(void);

AUDIO_STREAM *speech_stream = 0;
AUDIO_STREAM_SEGMENT *current_speech = 0;
float speech_system_master_volume = 1.0f;

int speech_system_active;
void (*speech_finished_callback_function)(void);

// FUNCTION: 0x475a20
void initialise_speech_system(void)
{
	if (!get_sound_system_active())
	{
		set_speech_system_active(0);
		return;
	}
	add_shutdown_function(deinitialise_speech_system);
	if (!get_speech_system_active())
		return;
	speech_stream = create_audio_stream();
	if (!speech_stream)
		set_speech_system_active(0);
}

// FUNCTION: 0x475a60
void deinitialise_speech_system(void)
{
	if (get_speech_system_active())
		destroy_audio_stream(speech_stream);
	speech_stream = 0;
}

// FUNCTION: 0x475a90
SOUND_BANK load_speech_bank_file(char *directory, char *name)
{
	char filename[MAX_PATH];
	MEMORY_POOL pool = get_temporary_memory_pool();
	SPEECH_BANK_FILE_ENTRY *entries;
	SPEECH_BANK_FILE_ENTRY *entry;
	int loop;
	int *data;
	int size;
	FILE *fp;
	int number_of_speeches;
	SOUND_BANK bank;

	safe_sprintf(filename, sizeof(filename), "%s\\%s.vpc", directory, name);
	size = file_size(filename);
	fp = safe_fopen(filename, "rb");
	if (!fp)
	{
#line 126 "\modules5\sound\pc\speech.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("File not found: %s", filename);
	}
	data = safe_malloc_aligned_memory(pool, size, 0);
	safe_fread(data, size, 1, fp);
	safe_fclose(fp);
	number_of_speeches = *data;
	entries = (SPEECH_BANK_FILE_ENTRY *)(data + 1);
	bank = create_speech_bank(number_of_speeches);

	for (loop = 0, entry = entries; loop < number_of_speeches; loop++, entry++)
	{
		SOUND_SPEECH *speech = add_speech_to_bank(bank);

		safe_sprintf(speech->filename, sizeof(speech->filename), "%s\\%s.wav", directory, entry->filename);
		safe_sprintf(speech->name, sizeof(speech->name), entry->name);
	}

	safe_free(pool, data);
	return bank;
}

// FUNCTION: 0x475bb0
SOUND_ID find_speech(SOUND_BANK bank, char *name)
{
	int number_of_speeches;
	SOUND_SPEECH *speeches = get_bank_speeches(bank, &number_of_speeches);
	int loop;

	for (loop = 0; loop < number_of_speeches; loop++)
	{
		if (stricmp(name, speeches[loop].name) == 0)
		{
			SOUND_ID speech;

			speech.type = SOUND_BANK_TYPE_SPEECH;
			speech.stamp = bank.stamp;
			speech.bank = bank.index;
			speech.index = loop;
			return speech;
		}
	}

	return invalid_sound_id;
}

// FUNCTION: 0x475c70
void load_speech(SOUND_ID id)
{
	SOUND_SPEECH *speech = get_speech(id);

	if (speech->loaded)
		return;
	if (get_speech_system_active())
		speech->segment = load_audio_stream_segment(speech_stream, speech->filename);
	speech->loaded = 1;
}

// FUNCTION: 0x475cc0
int play_speech(SOUND_ID id)
{
	SOUND_SPEECH *speech = get_speech(id);

	if (get_speech_system_active())
	{
		if (!speech->loaded)
			speech->segment = load_audio_stream_segment(speech_stream, speech->filename);
		play_audio_stream(speech_stream, speech->segment);
	}
	current_speech = speech->segment;
	return 1;
}

// FUNCTION: 0x475d20
int pause_speech(void)
{
	if (!get_speech_system_active())
		return 0;
	pause_audio_stream(speech_stream, current_speech);
	return 1;
}

// FUNCTION: 0x475d50
int resume_speech(void)
{
	if (!speech_system_active)
		return 0;
	resume_audio_stream(speech_stream, current_speech);
	return 1;
}

// FUNCTION: 0x475d80
int stop_speech(void)
{
	if (!speech_system_active)
		return 0;
	stop_audio_stream(speech_stream);
	return 1;
}

// FUNCTION: 0x475da0
int get_speech_playing(void)
{
	if (!current_speech || !speech_system_active)
		return 0;
	return get_audio_stream_playing(speech_stream, current_speech);
}

// FUNCTION: 0x475dd0
void register_speech_finished_callback_function(void (*function)(void))
{
	if (!speech_system_active)
		return;
	speech_finished_callback_function = function;
}

// FUNCTION: 0x475de0
int update_speech_system(void)
{
	if (!speech_stream || !speech_system_active)
		return 0;
	if (update_audio_stream(speech_stream) == 1 && speech_finished_callback_function)
		speech_finished_callback_function();
	return 1;
}

// FUNCTION: 0x475e20
void set_sound_system_speech_master_volume(float volume)
{
	speech_system_master_volume = volume;
	if (!speech_system_active || !speech_stream)
		return;
	set_audio_stream_volume(speech_stream, volume);
}

// FUNCTION: 0x475e60
float get_sound_system_speech_master_volume(void)
{
	return speech_system_master_volume;
}

// FUNCTION: 0x475e70
void set_speech_system_active(int active)
{
	speech_system_active = active;
}

// FUNCTION: 0x475e80
int get_speech_system_active(void)
{
	return speech_system_active;
}
