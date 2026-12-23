/* The music of the menus and the races: banks of tracks in playlists. Original range 0x51d580-0x51d6ea; file name unknown.
   Function names are from FR2 where it has them. */

#include <mus.h>
#include <playlist.h>
#include <snd_init.h>
#include <soundtrk.h>

#define MUSIC_PLAYLIST_SIZE 16
#define MUSIC_GROUP_FRONTEND 2
#define MUSIC_GROUP_INGAME 4
#define MUSIC_GROUP_ALL -1

extern int get_current_driver_profile_index(void);

void soundtrack_frontend_finished_callback(void);
void soundtrack_ingame_finished_callback(void);

SOUND_BANK frontend_music_bank;
SOUND_BANK ingame_music_bank;

// FUNCTION: 0x51d580
void initialise_soundtrack_system(void)
{
	initialise_music_system();
	initialise_music_playlist_system();
	create_music_playlist(MUSIC_PLAYLIST_SIZE);
}

// FUNCTION: 0x51d5a0
void deinitialise_soundtrack_system(void)
{
	destroy_music_playlist();
	deinitialise_music_playlist_system();
	deinitialise_music_system();
}

// FUNCTION: 0x51d5b0
void load_ingame_soundtrack(void)
{
	clear_music_playlist();
	ingame_music_bank = load_music_bank_file("SND\\MUSIC\\INGAME", "INGAME");
	if (get_sound_bank_valid(ingame_music_bank))
		add_bank_to_music_playlist(ingame_music_bank, MUSIC_GROUP_INGAME);
	shuffle_music_playlist();
}

// FUNCTION: 0x51d5f0
void load_frontend_soundtrack(void)
{
	clear_music_playlist();
	frontend_music_bank = load_music_bank_file("SND\\MUSIC\\FRONTEND", "FRONTEND");
	if (get_sound_bank_valid(frontend_music_bank))
		add_bank_to_music_playlist(frontend_music_bank, MUSIC_GROUP_FRONTEND);
	shuffle_music_playlist();
}

// FUNCTION: 0x51d630
void start_frontend_music(void)
{
	int profile_index;
	float volume;

	register_music_finished_callback_function(soundtrack_frontend_finished_callback);
	profile_index = get_current_driver_profile_index();
	if (profile_index < 0)
		volume = 0.5f;
	else
		volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND);
	set_application_menu_music_volume(volume);
	if (profile_index >= 0 && profile_index < 3)
		play_next_music_playlist_track(MUSIC_GROUP_ALL);
}

// FUNCTION: 0x51d690
void start_ingame_music(void)
{
	register_music_finished_callback_function(soundtrack_ingame_finished_callback);
	set_application_ingame_music_volume(get_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME));
	play_next_music_playlist_track(MUSIC_GROUP_ALL);
}

// FUNCTION: 0x51d6c0
int stop_music(void)
{
	return stop_music_track();
}

// FUNCTION: 0x51d6d0
void soundtrack_frontend_finished_callback(void)
{
	play_next_music_playlist_track(MUSIC_GROUP_ALL);
}

// FUNCTION: 0x51d6e0
void soundtrack_ingame_finished_callback(void)
{
	play_next_music_playlist_track(MUSIC_GROUP_ALL);
}
