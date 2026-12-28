/* \modules5\sound\pc\mus.c: the music. Banks of WMA tracks, listed in an .MPC file and played by wma.c. */

#include <string.h>
#include <memalloc.h>
#include <safestr.h>
#include <files.h>
#include <debug.h>
#include <winmain.h>
#include <soundsys.h>
#include <sndbank.h>
#include <wma.h>

void deinitialise_music_system(void);

MEMORY_POOL music_system_memory_pool = NO_MEMORY_POOL;
float music_system_master_volume = 1.0f;

int music_system_active;

// FUNCTION: 0x475620
void initialise_music_system(void)
{
	if (!music_system_active)
		return;
	music_system_memory_pool = create_memory_pool("Music System");
	if (!get_sound_system_active())
	{
		music_system_active = 0;
		return;
	}
	initialise_wma_system();
	add_shutdown_function(deinitialise_music_system);
}

// FUNCTION: 0x475660
void deinitialise_music_system(void)
{
	if (!music_system_active)
		return;
	deinitialise_wma_system();
	music_system_active = 0;
}

// FUNCTION: 0x475680
SOUND_BANK load_music_bank_file(char *directory, char *name)
{
	char filename[SOUND_FILENAME_LENGTH];
	char track_name[SOUND_NAME_LENGTH];
	int number_of_tracks;
	FILE *fp;
	SOUND_BANK bank;
	int loop;

	if (!music_system_active)
		return invalid_sound_bank;
	safe_sprintf(filename, sizeof(filename), "%s\\%s.MPC", directory, name);
	fp = safe_fopen(filename, "rb");
	if (!fp)
	{
#line 157 "\modules5\sound\pc\mus.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("File not found: %s", filename);
	}
	safe_fread(&number_of_tracks, sizeof(number_of_tracks), 1, fp);
	if (number_of_tracks <= 0)
	{
#line 164 "\modules5\sound\pc\mus.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Music Bank %s\\%s Contains No Tracks", directory, name);
	}
	bank = create_music_bank(number_of_tracks);

	for (loop = 0; loop < number_of_tracks; loop++)
	{
		SOUND_MUSIC *track = add_music_to_bank(bank);

		safe_fread(track_name, sizeof(track_name), 1, fp);
		safe_strcpy(track->name, sizeof(track->name), track_name);
		safe_sprintf(track->filename, sizeof(track->filename), "%s\\%s.WMA", directory, track_name);
	}

	safe_fclose(fp);
	return bank;
}

// FUNCTION: 0x4757d0
int get_number_of_music_tracks(SOUND_BANK bank)
{
	int number_of_tracks;

	get_bank_music(bank, &number_of_tracks);
	return number_of_tracks;
}

// FUNCTION: 0x4757f0
SOUND_ID find_music_track(SOUND_BANK bank, char *name)
{
	int number_of_tracks;
	SOUND_MUSIC *music = get_bank_music(bank, &number_of_tracks);
	int loop;

	for (loop = 0; loop < number_of_tracks; loop++)
	{
		if (strcmp(name, music[loop].name) == 0)
		{
			SOUND_ID track;

			track.type = bank.type;
			track.stamp = bank.stamp;
			track.bank = bank.index;
			track.index = loop;
			return track;
		}
	}

	return invalid_sound_id;
}

// FUNCTION: 0x4758c0
SOUND_ID get_music_track(SOUND_BANK bank, int index)
{
	int number_of_tracks;
	SOUND_ID track;

	get_bank_music(bank, &number_of_tracks);
	track.type = bank.type;
	track.stamp = bank.stamp;
	track.bank = bank.index;
	track.index = index;
	return track;
}

// FUNCTION: 0x475930
int play_music_track(SOUND_ID track)
{
	if (!music_system_active)
		return 0;
	play_wma_file(get_music(track)->filename);
	return 1;
}

// FUNCTION: 0x475950
int stop_music_track(void)
{
	if (!music_system_active)
		return 0;
	stop_wma_file();
	return 1;
}

// FUNCTION: 0x475970
int pause_music_track(void)
{
	if (!music_system_active)
		return 0;
	pause_wma_file();
	return 1;
}

// FUNCTION: 0x475990
int resume_music_track(void)
{
	if (!music_system_active)
		return 0;
	resume_wma_file();
	return 1;
}

// FUNCTION: 0x4759b0
int get_music_track_playing(void)
{
	if (!music_system_active)
		return 0;
	return get_wma_file_playing();
}

// FUNCTION: 0x4759c0
void register_music_finished_callback_function(void (*function)(void))
{
	if (!music_system_active)
		return;
	register_wma_finished_callback_function(function);
}

// FUNCTION: 0x4759d0
int update_music_system(void)
{
	update_wma_system();
	return 1;
}

// FUNCTION: 0x4759e0
void set_sound_system_music_master_volume(float volume)
{
	music_system_master_volume = volume;
	if (!music_system_active)
		return;
	set_wma_volume(volume);
}

// FUNCTION: 0x475a10
float get_sound_system_music_master_volume(void)
{
	return music_system_master_volume;
}
