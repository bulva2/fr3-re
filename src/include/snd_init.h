/* \fr3\source\appsound\snd_init.c: the sounds of the menus, the volumes and their balance. Header name is ours; function
   names are from FR2 where it has them. */
#ifndef SND_INIT_H
#define SND_INIT_H

#include <soundgrp.h>

enum SOUND_EFFECT_2D_TYPES
{
	SOUND_EFFECT_2D_TYPE_INVALID,
	SOUND_EFFECT_2D_TYPE_UI_ACCEPT,
	SOUND_EFFECT_2D_TYPE_UI_BACK,
	SOUND_EFFECT_2D_TYPE_UI_BOOST_EMPTY,
	SOUND_EFFECT_2D_TYPE_UI_BOOST_ON,
	SOUND_EFFECT_2D_TYPE_UI_CLOCK,
	SOUND_EFFECT_2D_TYPE_UI_COUNTDOWN,
	SOUND_EFFECT_2D_TYPE_UI_GO,
	SOUND_EFFECT_2D_TYPE_UI_HORIZONTAL,
	SOUND_EFFECT_2D_TYPE_UI_LOCKED,
	SOUND_EFFECT_2D_TYPE_UI_NEGATIVE,
	SOUND_EFFECT_2D_TYPE_UI_POSITIVE,
	SOUND_EFFECT_2D_TYPE_UI_RACE_ICON_ON,
	SOUND_EFFECT_2D_TYPE_UI_RECHARGE,
	SOUND_EFFECT_2D_TYPE_UI_SLIDE,
	SOUND_EFFECT_2D_TYPE_UI_TIMER_SLIDE,
	SOUND_EFFECT_2D_TYPE_UI_VERTICAL,
	SOUND_EFFECT_2D_TYPE_UI_WARNING,
	NUM_SOUND_EFFECT_2D_TYPES
};

/* the volumes a player has set (get_driver_profile_option) */
enum VOLUME_OPTIONS
{
	VOLUME_OPTION_MUSIC_INGAME = 2,
	VOLUME_OPTION_MUSIC_FRONTEND,
	VOLUME_OPTION_SOUND_EFFECTS,
	VOLUME_OPTION_SPEECH
};

extern float get_driver_profile_volume(int option);

extern void initialise_application_sound_system(void);
extern void deinitialise_application_sound_system(void);
extern void initialise_application_2d_sounds(void);
extern void deinitialise_application_2d_sounds(void);
extern void play_application_2d_sound_effect(int sound_effect_2d_type);
extern void play_application_ingame_2d_sound_effect(int sound_effect_2d_type);
extern void play_application_looping_2d_sound_effect(int sound_effect_2d_type);
extern void stop_application_2d_sound_effect(int sound_effect_2d_type);
extern void resume_application_2d_sounds(void);
extern void initialise_application_sound_effect_volume(void);
extern void initialise_application_menu_music_volume(void);
extern void set_application_sound_effects_volume(float volume);
extern void set_application_ingame_music_volume(float volume);
extern void set_application_replay_music_volume(float volume);
extern void set_application_menu_music_volume(float volume);
extern void set_application_speech_volume(float volume);
extern void set_application_volumes(void);
extern void initialise_volume_balance_data(void);
extern void set_volume_balancing_mode(int balance_type);
extern float get_balanced_volume_for_sound_instance(SOUND_SAMPLE *instance, float volume);
extern void set_sound_group_balanced_volumes_from_desired_volume(SOUND_GROUP *group, float volume);
extern void restore_application_music_volume(void);
extern void set_application_music_volume_for_speech(int speech_started);

#endif
