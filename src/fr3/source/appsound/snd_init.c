/* \fr3\source\appsound\snd_init.c: the sounds of the menus, the volumes the player has set and their balance (read from
   "volumes"). Original range 0x51cf20-0x51d573. Function names are from FR2 where it has them. */

#include <string.h>
#include <gamepool.h>
#include <files.h>
#include <file_tag.h>
#include <debug.h>
#include <soundsys.h>
#include <soundgrp.h>
#include <speech.h>
#include <mus.h>
#include <gametype.h>
#include <gameflow.h>
#include <snd_init.h>
#include <soundtrk.h>

#define SOUND_MEMORY_POOL 0x43

enum VOLUME_BALANCE_MODE_TYPES
{
	VOLUME_BALANCE_MODE_TYPE_INVALID,
	VOLUME_BALANCE_MODE_TYPE_ATTRACT,
	VOLUME_BALANCE_MODE_TYPE_INGAME,
	VOLUME_BALANCE_MODE_TYPE_UI
};

enum VOLUME_BALANCE_TYPES
{
	VOLUME_BALANCE_TYPE_INVALID,
	VOLUME_BALANCE_TYPE_CAR_CRASH,
	VOLUME_BALANCE_TYPE_CAR_ENGINE,
	VOLUME_BALANCE_TYPE_CAR_SECONDARY,
	VOLUME_BALANCE_TYPE_CAR_TYRES,
	VOLUME_BALANCE_TYPE_ENVIRONMENT,
	VOLUME_BALANCE_TYPE_ENVIRONMENT_ANIMATED,
	VOLUME_BALANCE_TYPE_MUSIC_INGAME,
	VOLUME_BALANCE_TYPE_MUSIC_FRONTEND,
	VOLUME_BALANCE_TYPE_MUSIC_REPLAY,
	VOLUME_BALANCE_TYPE_SPEECH,
	VOLUME_BALANCE_TYPE_UI,
	NUM_VOLUME_BALANCE_TYPES
};

extern int get_current_driver_profile_index(void);
extern int get_player_race_running(void);
extern int get_replay_mode(void);

char *sound_effect_2d_names[NUM_SOUND_EFFECT_2D_TYPES] =
{
	"SOUND_EFFECT_2D_TYPE_INVALID",
	"SOUND_SAMPLE_UI_ACCEPT",
	"SOUND_SAMPLE_UI_BACK",
	"SOUND_SAMPLE_UI_BOOST_EMPTY",
	"SOUND_SAMPLE_UI_BOOST_ON",
	"SOUND_SAMPLE_UI_CLOCK",
	"SOUND_SAMPLE_UI_COUNTDOWN",
	"SOUND_SAMPLE_UI_GO",
	"SOUND_SAMPLE_UI_HORIZONTAL",
	"SOUND_SAMPLE_UI_LOCKED",
	"SOUND_SAMPLE_UI_NEGATIVE",
	"SOUND_SAMPLE_UI_POSITIVE",
	"SOUND_SAMPLE_UI_RACE_ICON_ON",
	"SOUND_SAMPLE_UI_RECHARGE",
	"SOUND_SAMPLE_UI_SLIDE",
	"SOUND_SAMPLE_UI_TIMER_SLIDE",
	"SOUND_SAMPLE_UI_VERTICAL",
	"SOUND_SAMPLE_UI_WARNING"
};

int sound_effects_2d_loaded = 0;

char *volume_balance_types_names[NUM_VOLUME_BALANCE_TYPES] =
{
	"VOLUME_BALANCE_TYPE_INVALID",
	"VOLUME_BALANCE_TYPE_CAR_CRASH",
	"VOLUME_BALANCE_TYPE_CAR_ENGINE",
	"VOLUME_BALANCE_TYPE_CAR_SECONDARY",
	"VOLUME_BALANCE_TYPE_CAR_TYRES",
	"VOLUME_BALANCE_TYPE_ENVIRONMENT",
	"VOLUME_BALANCE_TYPE_ENVIRONMENT_ANIMATED",
	"VOLUME_BALANCE_TYPE_MUSIC_INGAME",
	"VOLUME_BALANCE_TYPE_MUSIC_FRONTEND",
	"VOLUME_BALANCE_TYPE_MUSIC_REPLAY",
	"VOLUME_BALANCE_TYPE_SPEECH",
	"VOLUME_BALANCE_TYPE_UI"
};

float global_balance_max_volumes[NUM_VOLUME_BALANCE_MODE_TYPES][NUM_VOLUME_BALANCE_TYPES];
int global_volume_balance_mode;
float current_sound_effects_volume;
float current_music_volume;
SOUND_GROUP *sound_group_2d[NUM_SOUND_EFFECT_2D_TYPES];
SOUND_BANK sound_bank_2d;
MEMORY_POOL sound_memory_pool;

// FUNCTION: 0x51cf20
void initialise_application_sound_system(void)
{
	sound_memory_pool = get_game_memory_pool(SOUND_MEMORY_POOL);
	initialise_volume_balance_data();
	initialise_soundtrack_system();
}

// FUNCTION: 0x51cf40
void deinitialise_application_sound_system(void)
{
	deinitialise_soundtrack_system();
}

// FUNCTION: 0x51cf50
void initialise_application_2d_sounds(void)
{
	int loop;

	if (sound_effects_2d_loaded)
		return;
	memset(sound_group_2d, 0, sizeof(sound_group_2d));
	sound_bank_2d = load_sound_bank_file("SND", "UI");
	if (!get_sound_bank_valid(sound_bank_2d))
		return;
	for (loop = SOUND_EFFECT_2D_TYPE_INVALID + 1; loop < NUM_SOUND_EFFECT_2D_TYPES; loop++)
	{
		SOUND_ID id;

		sound_group_2d[loop] = create_sound_group(sound_memory_pool, 0, 0);
		id = find_sound_sample(sound_bank_2d, sound_effect_2d_names[loop]);
		if (get_sound_id_valid(id))
		{
			SOUND_SAMPLE *instance = create_sound_instance(sound_memory_pool, sound_group_2d[loop], id);

			set_sound_instance_frequency(instance, get_system_sound_sample_default_frequency(id));
			set_sound_instance_user_data(instance, (void *)VOLUME_BALANCE_TYPE_UI);
		}
		set_sound_group_priority(sound_group_2d[loop], 1.0f);
		set_sound_group_volume(sound_group_2d[loop], 1.0f);
	}
	sound_effects_2d_loaded = 1;
}

// FUNCTION: 0x51d040
void deinitialise_application_2d_sounds(void)
{
	int loop;

	for (loop = SOUND_EFFECT_2D_TYPE_INVALID + 1; loop < NUM_SOUND_EFFECT_2D_TYPES; loop++)
		if (sound_group_2d[loop])
		{
			destroy_sound_group(sound_memory_pool, sound_group_2d[loop]);
			sound_group_2d[loop] = 0;
		}
	sound_effects_2d_loaded = 0;
}

// FUNCTION: 0x51d080
void play_application_2d_sound_effect(int sound_effect_2d_type)
{
	if (sound_group_2d[sound_effect_2d_type])
		play_sound_group(sound_group_2d[sound_effect_2d_type], 2);
}

// FUNCTION: 0x51d0a0
void play_application_ingame_2d_sound_effect(int sound_effect_2d_type)
{
	if (get_replay_mode() != 3 && sound_group_2d[sound_effect_2d_type])
		play_sound_group(sound_group_2d[sound_effect_2d_type], 2);
}

// FUNCTION: 0x51d0d0
void play_application_looping_2d_sound_effect(int sound_effect_2d_type)
{
	if (sound_group_2d[sound_effect_2d_type])
		play_sound_group(sound_group_2d[sound_effect_2d_type], 1);
}

// FUNCTION: 0x51d0f0
void stop_application_2d_sound_effect(int sound_effect_2d_type)
{
	if (sound_group_2d[sound_effect_2d_type])
		stop_sound_group(sound_group_2d[sound_effect_2d_type]);
}

// FUNCTION: 0x51d110
void resume_application_2d_sounds(void)
{
	int loop;

	for (loop = SOUND_EFFECT_2D_TYPE_INVALID + 1; loop < NUM_SOUND_EFFECT_2D_TYPES; loop++)
		if (sound_group_2d[loop])
			resume_sound_group(sound_group_2d[loop]);
}

// FUNCTION: 0x51d140
void initialise_application_sound_effect_volume(void)
{
	float volume;

	if (get_current_driver_profile_index() < 0)
		volume = 0.5f;
	else
		volume = get_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS);
	set_sound_system_sfx_master_volume(volume);
}

// FUNCTION: 0x51d180
void initialise_application_menu_music_volume(void)
{
	float volume;

	if (get_current_driver_profile_index() < 0)
		volume = 0.5f;
	else
		volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND);
	set_application_menu_music_volume(volume);
}

// FUNCTION: 0x51d1c0
void set_application_sound_effects_volume(float volume)
{
	set_sound_system_sfx_master_volume(volume);
}

// FUNCTION: 0x51d1d0
void set_application_ingame_music_volume(float volume)
{
	get_gameflow_race_state();
	volume *= global_balance_max_volumes[VOLUME_BALANCE_MODE_TYPE_INGAME][VOLUME_BALANCE_TYPE_MUSIC_INGAME];
	set_sound_system_music_master_volume(volume);
}

// FUNCTION: 0x51d1f0
void set_application_replay_music_volume(float volume)
{
	volume *= global_balance_max_volumes[VOLUME_BALANCE_MODE_TYPE_INGAME][VOLUME_BALANCE_TYPE_MUSIC_REPLAY];
	set_sound_system_music_master_volume(volume);
}

// FUNCTION: 0x51d210
void set_application_menu_music_volume(float volume)
{
	volume *= global_balance_max_volumes[VOLUME_BALANCE_MODE_TYPE_UI][VOLUME_BALANCE_TYPE_MUSIC_FRONTEND];
	set_sound_system_music_master_volume(volume);
}

// FUNCTION: 0x51d230
void set_application_speech_volume(float volume)
{
	volume *= global_balance_max_volumes[global_volume_balance_mode][VOLUME_BALANCE_TYPE_SPEECH];
	set_sound_system_speech_master_volume(volume);
}

// FUNCTION: 0x51d260
void set_application_volumes(void)
{
	float volume;

	if (get_player_race_running())
	{
		volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME);
		set_application_ingame_music_volume(volume);
	}
	else
	{
		volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND);
		set_application_menu_music_volume(volume);
	}
	volume = get_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS);
	set_application_sound_effects_volume(volume);
	volume = get_driver_profile_volume(VOLUME_OPTION_SPEECH);
	set_application_speech_volume(volume);
}

// FUNCTION: 0x51d2d0
void initialise_volume_balance_data(void)
{
	TAG_MEMORY_FILE *file_ptr;

	memset(global_balance_max_volumes, 0, sizeof(global_balance_max_volumes));
	set_volume_balancing_mode(VOLUME_BALANCE_MODE_TYPE_UI);
	file_ptr = load_tag_memory_file(get_game_memory_pool(SOUND_MEMORY_POOL), "volumes", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	while (1)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			int balance_index;
			int mode;

			case FILE_TAG_TYPE:
				mode = get_next_file_enum(file_ptr, volume_balance_mode_type_names, NUM_VOLUME_BALANCE_MODE_TYPES);
				for (balance_index = 0; balance_index < NUM_VOLUME_BALANCE_TYPES - 1; balance_index++)
				{
					int type = get_next_file_enum(file_ptr, volume_balance_types_names, NUM_VOLUME_BALANCE_TYPES);
					float volume = get_next_file_float(file_ptr);

					global_balance_max_volumes[mode][type] = volume;
				}
				break;
			case FILE_TAG_END:
				close_tag_memory_file(get_game_memory_pool(SOUND_MEMORY_POOL), file_ptr);
				return;
			default:
#line 590 "\fr3\source\appsound\snd_init.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("initialise_volume_balance_data: unknown data file tag %d", tag);
				break;
		}
	}
}

// FUNCTION: 0x51d3c0
void set_volume_balancing_mode(int balance_type)
{
	int loop;

	global_volume_balance_mode = balance_type;
	for (loop = SOUND_EFFECT_2D_TYPE_INVALID + 1; loop < NUM_SOUND_EFFECT_2D_TYPES; loop++)
		if (sound_group_2d[loop])
			set_sound_group_balanced_volumes_from_desired_volume(sound_group_2d[loop], 1.0f);
}

// FUNCTION: 0x51d400
float get_balanced_volume_for_sound_instance(SOUND_SAMPLE *instance, float volume)
{
	int balance_type = (int)get_sound_instance_user_data(instance);

	return volume * global_balance_max_volumes[global_volume_balance_mode][balance_type];
}

// FUNCTION: 0x51d430
void set_sound_group_balanced_volumes_from_desired_volume(SOUND_GROUP *group, float volume)
{
	SOUND_SAMPLE *instance;

	for (instance = group->samples; instance; instance = instance->next)
		set_sound_instance_volume(instance, get_balanced_volume_for_sound_instance(instance, volume));
}

/* Called when a speech has finished. */
// FUNCTION: 0x51d470
void restore_application_music_volume(void)
{
	set_application_music_volume_for_speech(0);
}

/* The music is turned down while somebody speaks, if it would drown the speech. */
// FUNCTION: 0x51d480
void set_application_music_volume_for_speech(int speech_started)
{
	float speech_volume = get_driver_profile_volume(VOLUME_OPTION_SPEECH);
	float volume;

	if (speech_started)
	{
		float reduction;
		float maximum;

		current_sound_effects_volume = get_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS);
		if (get_player_race_running() || get_gameflow_race_state() == 5)
			current_music_volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME);
		else
			current_music_volume = get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND);
		reduction = current_music_volume * 0.3f;
		maximum = current_music_volume + reduction;
		if (speech_volume >= current_music_volume && speech_volume < maximum)
			volume = current_music_volume - reduction;
		else
			volume = current_music_volume;
		register_speech_finished_callback_function(restore_application_music_volume);
	}
	else
		volume = current_music_volume;
	if (get_player_race_running() || get_gameflow_race_state() == 5)
		set_application_ingame_music_volume(volume);
	else
		set_application_menu_music_volume(volume);
}
