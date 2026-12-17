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
extern void func_493c40(int players);
extern void func_493cb0(void);
extern int func_493d80(char *name);
extern void func_493e20(void);
extern void func_4941c0(int players);
extern void func_494240(void);
extern void func_494270(void);
extern int func_49c5c0(void);

int application_sounds_loaded = 0;
int misc_sound_bank = 0;

// FUNCTION: 0x51ce20
void load_frontend_sounds(void)
{
	reset_sound_bank_system();
	func_493e20();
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
	func_493e20();
	reset_sound_bank_system();
	application_sounds_loaded = 0;
}

// FUNCTION: 0x51ce80
void load_ingame_sounds(void)
{
	int players = func_49c5c0();

	reset_sound_bank_system();
	func_493c40(players);
	func_493e20();
	func_4941c0(players);
	load_sound_effect_banks();
	initialise_application_2d_sounds();
	misc_sound_bank = func_493d80("MISC");
	initialise_application_speech();
	load_ingame_soundtrack();
	application_sounds_loaded = 2;
}

// FUNCTION: 0x51ced0
void unload_ingame_sounds(void)
{
	stop_music();
	func_494270();
	func_494240();
	func_493cb0();
	deinitialise_application_2d_sounds();
	misc_sound_bank = 0;
	deinitialise_application_speech();
	destroy_all_sound_groups();
	func_493e20();
	reset_sound_bank_system();
	application_sounds_loaded = 0;
}

// FUNCTION: 0x51cf10
int get_misc_sound_bank(void)
{
	return misc_sound_bank;
}
