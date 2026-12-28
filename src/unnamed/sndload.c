/* Loading the sounds of the menus and of a race. Original range 0x51ce20-0x51cf16; file name and function names are unknown, these
   are ours. */

#include <soundsys.h>
#include <soundgrp.h>
#include <snd_init.h>
#include <as_spch.h>
#include <soundtrk.h>

extern void reset_sound_bank_system(void);
extern void fade_out_music_and_speech(void);
extern void load_sound_effect_banks(void);
extern void initialise_any_sounds(int players);
extern void deinitialise_any_sounds(void);
extern int get_cached_sound_bank(char *name);
extern void reset_sound_bank_cache(void);
extern void initialise_car_sounds(int players);
extern void deinitialise_car_sounds(void);
extern void destroy_car_sounds(void);
extern int get_gameflow_number_of_players(void);

int application_sounds_loaded = 0;
int misc_sound_bank = 0;

// FUNCTION: 0x51ce20
void load_frontend_sounds(void)
{
	reset_sound_bank_system();
	reset_sound_bank_cache();
	initialise_application_2d_sounds();
	initialise_application_speech();
	load_frontend_soundtrack();
	application_sounds_loaded = 1;
}

// FUNCTION: 0x51ce50
void unload_frontend_sounds(void)
{
	fade_out_music_and_speech();
	stop_music();
	deinitialise_application_2d_sounds();
	deinitialise_application_speech();
	destroy_all_sound_groups();
	reset_sound_bank_cache();
	reset_sound_bank_system();
	application_sounds_loaded = 0;
}

// FUNCTION: 0x51ce80
void load_ingame_sounds(void)
{
	int players = get_gameflow_number_of_players();

	reset_sound_bank_system();
	initialise_any_sounds(players);
	reset_sound_bank_cache();
	initialise_car_sounds(players);
	load_sound_effect_banks();
	initialise_application_2d_sounds();
	misc_sound_bank = get_cached_sound_bank("MISC");
	initialise_application_speech();
	load_ingame_soundtrack();
	application_sounds_loaded = 2;
}

// FUNCTION: 0x51ced0
void unload_ingame_sounds(void)
{
	stop_music();
	destroy_car_sounds();
	deinitialise_car_sounds();
	deinitialise_any_sounds();
	deinitialise_application_2d_sounds();
	misc_sound_bank = 0;
	deinitialise_application_speech();
	destroy_all_sound_groups();
	reset_sound_bank_cache();
	reset_sound_bank_system();
	application_sounds_loaded = 0;
}

// FUNCTION: 0x51cf10
int get_misc_sound_bank(void)
{
	return misc_sound_bank;
}
