/* \fr3\source\gamedata\gd_funcs.c: the game's settings and the driver profiles: their default values, the list of what is saved, the driver
   rating and the getters and setters of the options. Original range 0x4a0360-0x4a297d. Member names are from the strings of the save list,
   function names are FR2's where it has them, ours otherwise. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <fpu.h>
#include <guid.h>
#include <linklist.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <gametype.h>
#include <db_comp.h>
#include <gd_funcs.h>
#include "../database/db_car.h"

#define GAME_POOL_GAME_DATA 0x35
#define NUM_ONLINE_RANKING_LEVELS 8

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define ADD_TO_SAVE_LIST(data, size, slot) add_to_save_list(data, #data, size, slot)

/* the place of a player's or a volume's value among a profile's others */
#define SAVE_SLOT(profile, number, index) (((profile) + 1) * (number) + ((index) + 1))

typedef struct COMPETITION_DATA_STRUCT
{
	int id;
} COMPETITION_DATA;

typedef struct ONLINE_STANDING_STRUCT
{
	int state;
	int ranking_points;
	int position;
	int pad;
} ONLINE_STANDING;

extern void add_to_save_list(void *data, const char *name, int size, int slot);
extern void add_unlocking_list_to_save_list(void);
extern void initialise_highscore_tables(void);
extern void deinitialise_highscore_tables(void);
extern void reset_highscore_tables(int profile_index);
extern void set_default_highscores(void);
extern void set_track_database_highscores(int profile_index);
extern int get_number_of_highscore_tracks(void);
extern void check_goals(int driver_profile_index, int type, int a, int b, int c, int level);
extern void lock_all_rewards(int driver_profile_index);
extern void initialise_competition(int driver_profile_index);
extern COMPETITION_DATA *get_current_competition(void);
extern int get_competition_table_position(int driver);
extern LINKED_LIST *get_car_database(void);
extern int get_number_of_items_in_car_database(void);
extern int get_number_of_competitions(void);
extern int get_number_of_standings(void);
extern int get_standing_id(int index);
extern int get_standing_latency(int index);
extern int get_standing_position(int index);
extern wchar_t *get_standing_name(int index);
extern int get_attract_mode_running(void);
extern int get_current_language(void);
extern void initialise_application_sound_effect_volume(void);
extern void initialise_application_menu_music_volume(void);
extern int assign_joystick(int i, const GUID *guid);
extern int get_default_widescreen_mode(void);
extern int get_local_network_race_machine_id(void);
extern void add_user_defined_controls_to_save_list(int profile_index);
extern void reset_user_defined_controls(int profile_index);
extern int get_user_defined_mapping_index(int player);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_ford_racing_type(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);
extern int *get_gameflow_race_results_ptr(void);
extern int get_competition_difficulty_level(void);
extern void add_competition_to_save_list(int driver_profile_index, int slot);

int game_data_initialised = 0;

int competition_position_points[7] = { 0, 10, 6, 4 };
int challenge_trophy_points[4] = { 0, 1, 2, 5 };
int driver_rating_points[NUM_DRIVER_RATING_TYPES] = { 0, 0, 20, 50, 100, 180, 280 };
int online_ranking_differences[NUM_ONLINE_RANKING_LEVELS] = { 0x80000000, -100, 0, 50, 100, 150, 200, 250 };
int online_ranking_rewards[NUM_ONLINE_RANKING_LEVELS] = { 0, 1, 1, 2, 3, 4, 5, 6 };

ONLINE_STANDING online_standings[MAX_ONLINE_RESULTS];
GAME_SETTINGS game_settings;
ONLINE_RESULT online_results;
int number_of_online_standings;
DRIVER_PROFILE driver_profiles[NUM_DRIVER_PROFILES];

// FUNCTION: 0x4a0360
void initialise_game_data(void)
{
	game_settings.current_driver_profile = -1;
	game_settings.screen_mode_type = get_default_widescreen_mode() ? 2 : 1;
	game_settings.screen_position_offset_x = 0;
	game_settings.screen_position_offset_y = 0;
	memset(driver_profiles, 0, sizeof(driver_profiles));
	initialise_highscore_tables();
	create_driver_rating_data();
	set_game_data_to_default_values();
	add_game_data_to_save_list();
	game_data_initialised = 1;
}

// FUNCTION: 0x4a03d0
void add_game_data_to_save_list(void)
{
	int profile_index;

	ADD_TO_SAVE_LIST(&game_settings.current_driver_profile, sizeof(int), 0);
	ADD_TO_SAVE_LIST(&game_settings.screen_mode_type, sizeof(int), 0);
	ADD_TO_SAVE_LIST(&game_settings.screen_position_offset_x, sizeof(int), 0);
	ADD_TO_SAVE_LIST(&game_settings.screen_position_offset_y, sizeof(int), 0);
	for (profile_index = 0; profile_index < NUM_DRIVER_PROFILES; profile_index++)
	{
		int size;
		int volume_type_index;
		int player_index;

		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].item_used_before, sizeof(driver_profiles[profile_index].item_used_before), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].cheat_flag, sizeof(driver_profiles[profile_index].cheat_flag), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].multiplayer_catchup_flag,
			sizeof(driver_profiles[profile_index].multiplayer_catchup_flag), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].mirror_enabled, sizeof(driver_profiles[profile_index].mirror_enabled), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].autosave_enabled, sizeof(driver_profiles[profile_index].autosave_enabled), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].track_map_enabled, sizeof(driver_profiles[profile_index].track_map_enabled), profile_index);
		ADD_TO_SAVE_LIST(driver_profiles [profile_index].name, sizeof(driver_profiles[profile_index].name), profile_index);
		ADD_TO_SAVE_LIST(driver_profiles [profile_index].high_score_name, sizeof(driver_profiles[profile_index].high_score_name), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].music_group_type, sizeof(driver_profiles[profile_index].music_group_type), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].soundtrack_name, sizeof(driver_profiles[profile_index].soundtrack_name), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].skill_level, sizeof(driver_profiles[profile_index].skill_level), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].best_drifting_distance,
			sizeof(driver_profiles[profile_index].best_drifting_distance), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].best_wheel_spin_time,
			sizeof(driver_profiles[profile_index].best_wheel_spin_time), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].best_air_distance, sizeof(driver_profiles[profile_index].best_air_distance), profile_index);
		ADD_TO_SAVE_LIST(driver_profiles [profile_index].driver_rating_data.competition_results,
			driver_profiles[profile_index].driver_rating_data.num_competitions * sizeof(int), profile_index);
		ADD_TO_SAVE_LIST(driver_profiles [profile_index].driver_rating_data.challenge_results,
			driver_profiles[profile_index].driver_rating_data.num_challenges * sizeof(int), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.num_challenges,
			sizeof(driver_profiles[profile_index].driver_rating_data.num_challenges), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.num_competitions,
			sizeof(driver_profiles[profile_index].driver_rating_data.num_competitions), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.points,
			sizeof(driver_profiles[profile_index].driver_rating_data.points), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.driver_rating,
			sizeof(driver_profiles[profile_index].driver_rating_data.driver_rating), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.online_position_wins,
			sizeof(driver_profiles[profile_index].driver_rating_data.online_position_wins), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driver_rating_data.online_ranking_points,
			sizeof(driver_profiles[profile_index].driver_rating_data.online_ranking_points), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].speed_units, sizeof(driver_profiles[profile_index].speed_units), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].audio_output_type, sizeof(driver_profiles[profile_index].audio_output_type), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].driving_model, sizeof(driver_profiles[profile_index].driving_model), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].model_traction_control_enabled,
			sizeof(driver_profiles[profile_index].model_traction_control_enabled), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].model_anti_lock_brakes_enabled,
			sizeof(driver_profiles[profile_index].model_anti_lock_brakes_enabled), profile_index);
		ADD_TO_SAVE_LIST(&driver_profiles [profile_index].model_automatic_gearbox_enabled,
			sizeof(driver_profiles[profile_index].model_automatic_gearbox_enabled), profile_index);
		size = get_number_of_highscore_tracks() * HIGHSCORE_TRACK_SIZE;
		ADD_TO_SAVE_LIST(driver_profiles [profile_index].high_score_database, size, profile_index);
		for (player_index = 0; player_index < NUM_PROFILE_PLAYERS; player_index++)
		{
			int slot = SAVE_SLOT(profile_index, 3, player_index);

			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].default_camera [player_index],
				sizeof(driver_profiles[profile_index].default_camera[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].combine_pedal_axis [player_index],
				sizeof(driver_profiles[profile_index].combine_pedal_axis[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].controller_vibration [player_index],
				sizeof(driver_profiles[profile_index].controller_vibration[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].force_feedback_enabled [player_index],
				sizeof(driver_profiles[profile_index].force_feedback_enabled[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].joystick_deadzone [player_index],
				sizeof(driver_profiles[profile_index].joystick_deadzone[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].joystick_linearity [player_index],
				sizeof(driver_profiles[profile_index].joystick_linearity[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].steering_wheel_deadzone [player_index],
				sizeof(driver_profiles[profile_index].steering_wheel_deadzone[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].steering_wheel_linearity [player_index],
				sizeof(driver_profiles[profile_index].steering_wheel_linearity[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].force_feedback_strength [player_index],
				sizeof(driver_profiles[profile_index].force_feedback_strength[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].model_pressure_sensitive_button_enabled [player_index],
				sizeof(driver_profiles[profile_index].model_pressure_sensitive_button_enabled[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].controller_mapping_type [player_index],
				sizeof(driver_profiles[profile_index].controller_mapping_type[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].controller_type [player_index],
				sizeof(driver_profiles[profile_index].controller_type[player_index]), slot);
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].device_guid [player_index],
				sizeof(driver_profiles[profile_index].device_guid[player_index]), slot);
		}
		for (volume_type_index = 0; volume_type_index < NUM_PROFILE_VOLUMES; volume_type_index++)
			ADD_TO_SAVE_LIST(&driver_profiles [profile_index].volumes [volume_type_index],
				sizeof(float), SAVE_SLOT(profile_index, NUM_PROFILE_VOLUMES, volume_type_index));
		add_user_defined_controls_to_save_list(profile_index);
		add_competition_to_save_list(profile_index, profile_index);
	}
	add_unlocking_list_to_save_list();
}

// FUNCTION: 0x4a0a80
void set_game_data_to_default_values(void)
{
	int profile_index;

	for (profile_index = 0; profile_index < NUM_DRIVER_PROFILES; profile_index++)
		set_driver_profile_to_default_values(profile_index);
}

// FUNCTION: 0x4a0aa0
void set_driver_profile_to_default_values(int profile_index)
{
	int i;

	driver_profiles[profile_index].autosave_enabled = 1;
	driver_profiles[profile_index].cheat_flag = 0;
	driver_profiles[profile_index].multiplayer_catchup_flag = 1;
	safe_wcscpy(driver_profiles[profile_index].name, DRIVER_PROFILE_NAME_LENGTH, L"");
	safe_wcscpy(driver_profiles[profile_index].high_score_name, DRIVER_PROFILE_NAME_LENGTH, driver_profiles[profile_index].name);
	driver_profiles[profile_index].skill_level = 1;
	for (i = 0; i < NUM_PROFILE_ITEMS; i++)
		driver_profiles[profile_index].item_used_before[i] = 0;
	driver_profiles[profile_index].best_drifting_distance = 0.0f;
	driver_profiles[profile_index].best_wheel_spin_time = 0.0f;
	driver_profiles[profile_index].best_air_distance = 0.0f;
	reset_driver_rating_data(profile_index);
	driver_profiles[profile_index].driving_model = 2;
	driver_profiles[profile_index].model_automatic_gearbox_enabled = 1;
	driver_profiles[profile_index].model_traction_control_enabled = 0;
	driver_profiles[profile_index].model_anti_lock_brakes_enabled = 0;
	driver_profiles[profile_index].mirror_enabled = 1;
	driver_profiles[profile_index].track_map_enabled = 1;
	if (get_current_language() == 0 || get_current_language() == 1)
		driver_profiles[profile_index].speed_units = 2;
	else
		driver_profiles[profile_index].speed_units = 1;
	driver_profiles[profile_index].audio_output_type = 0;
	for (i = 0; i < NUM_PROFILE_PLAYERS; i++)
	{
		driver_profiles[profile_index].default_camera[i] = 3;
		driver_profiles[profile_index].controller_type[i] = 1;
		driver_profiles[profile_index].controller_mapping_type[0] = 1;
		driver_profiles[profile_index].controller_mapping_type[1] = 2;
		memset(&driver_profiles[profile_index].device_guid[i], 0, sizeof(GUID));
		reset_user_defined_controls(profile_index);
		driver_profiles[profile_index].model_pressure_sensitive_button_enabled[i] = 1;
		driver_profiles[profile_index].controller_vibration[i] = 1;
		driver_profiles[profile_index].force_feedback_enabled[i] = 1;
		driver_profiles[profile_index].force_feedback_strength[i] = 0.666666f;
		driver_profiles[profile_index].combine_pedal_axis[i] = 1;
		driver_profiles[profile_index].steering_wheel_deadzone[i] = 0.2f;
		driver_profiles[profile_index].steering_wheel_linearity[i] = 0.8f;
		driver_profiles[profile_index].joystick_deadzone[i] = 0.66666f;
		driver_profiles[profile_index].joystick_linearity[i] = 0.5f;
		if (driver_profiles[profile_index].car_liveries[i])
			safe_free(get_game_memory_pool(GAME_POOL_GAME_DATA), driver_profiles[profile_index].car_liveries[i]);
		driver_profiles[profile_index].car_liveries[i] = build_car_database_car_livery_array();
	}
	driver_profiles[profile_index].music_group_type = 2;
	safe_swprintf(driver_profiles[profile_index].soundtrack_name, DRIVER_PROFILE_NAME_LENGTH, L"DEFAULT");
	driver_profiles[profile_index].volumes[1] = 0.7f;
	driver_profiles[profile_index].volumes[2] = 0.7f;
	driver_profiles[profile_index].volumes[3] = 0.7f;
	driver_profiles[profile_index].volumes[4] = 0.7f;
	driver_profiles[profile_index].volumes[5] = 0.7f;
	initialise_competition(profile_index);
	lock_all_rewards(profile_index);
	check_goals(profile_index, 7, 0, 0, 0, 0);
	set_track_database_highscores(profile_index);
	reset_highscore_tables(profile_index);
	set_default_highscores();
}

// FUNCTION: 0x4a0d60
void deinitialise_game_data(void)
{
	destroy_driver_rating_data();
	deinitialise_highscore_tables();
}

// FUNCTION: 0x4a0d70
void *get_driver_profile_high_score_database(int profile_index)
{
	return driver_profiles[profile_index].high_score_database;
}

// FUNCTION: 0x4a0d90
void set_driver_profile_high_score_database(int profile_index, void *high_score_database)
{
	driver_profiles[profile_index].high_score_database = high_score_database;
}

// FUNCTION: 0x4a0db0
void set_driver_profile_item_used_before(int item, int used)
{
	driver_profiles[get_current_driver_profile_index()].item_used_before[item] = used;
}

// FUNCTION: 0x4a0de0
int get_driver_profile_item_used_before(int item)
{
	return driver_profiles[get_current_driver_profile_index()].item_used_before[item];
}

// FUNCTION: 0x4a0e10
void set_driver_profile_cheat_flag(int profile_index, unsigned char flag)
{
	driver_profiles[profile_index].cheat_flag = flag;
}

// FUNCTION: 0x4a0e30
int get_driver_profile_cheat_flag(int profile_index)
{
	return driver_profiles[profile_index].cheat_flag;
}

// FUNCTION: 0x4a0e50
void set_driver_profile_multiplayer_catchup_flag(int profile_index, unsigned char flag)
{
	driver_profiles[profile_index].multiplayer_catchup_flag = flag;
}

// FUNCTION: 0x4a0e70
int get_driver_profile_multiplayer_catchup_flag(int profile_index)
{
	return driver_profiles[profile_index].multiplayer_catchup_flag;
}

// FUNCTION: 0x4a0e90
int get_driver_profile_used_flag(int profile_index)
{
	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return 0;
	if (wcslen(get_driver_profile_name(profile_index)) > 0)
		return 1;
	return 0;
}

// FUNCTION: 0x4a0eb0
void set_current_driver_profile_index(int profile_index)
{
	game_settings.current_driver_profile = profile_index;
	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	initialise_application_sound_effect_volume();
	initialise_application_menu_music_volume();
}

// FUNCTION: 0x4a0ed0
int get_current_driver_profile_index(void)
{
	return game_settings.current_driver_profile;
}

// FUNCTION: 0x4a0ee0
int get_current_driver_profile_valid(void)
{
	if (game_settings.current_driver_profile >= 0 && game_settings.current_driver_profile < NUM_DRIVER_PROFILES)
		return 1;
	return 0;
}

// FUNCTION: 0x4a0f00
void set_autosave_enabled(int enabled)
{
	int profile_index;

	for (profile_index = 0; profile_index < NUM_DRIVER_PROFILES; profile_index++)
		if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
			driver_profiles[profile_index].autosave_enabled = enabled;
}

// FUNCTION: 0x4a0f30
int get_autosave_enabled(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].autosave_enabled;
	return 0;
}

// FUNCTION: 0x4a0f60
void set_driver_profile_name(int profile_index, wchar_t *name)
{
	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	safe_wcscpy(driver_profiles[profile_index].name, DRIVER_PROFILE_NAME_LENGTH, name);
	safe_wcscpy(driver_profiles[profile_index].high_score_name, DRIVER_PROFILE_NAME_LENGTH, name);
}

// FUNCTION: 0x4a0fb0
wchar_t *get_driver_profile_name(int profile_index)
{
	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].name;
	return NULL;
}

// FUNCTION: 0x4a0fe0
void set_driver_profile_high_score_name(wchar_t *name)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	safe_wcscpy(driver_profiles[profile_index].high_score_name, DRIVER_PROFILE_NAME_LENGTH, name);
}

// FUNCTION: 0x4a1020
wchar_t * get_driver_profile_high_score_name(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].high_score_name;
	return NULL;
}

// FUNCTION: 0x4a1050
void set_driver_profile_driver_rating_points(int points)
{
	driver_profiles[get_current_driver_profile_index()].driver_rating_data.points = points;
}

// FUNCTION: 0x4a1080
int get_driver_profile_driver_rating_points(void)
{
	return driver_profiles[get_current_driver_profile_index()].driver_rating_data.points;
}

// FUNCTION: 0x4a10a0
void set_driver_profile_driver_rating(int driver_rating)
{
	driver_profiles[get_current_driver_profile_index()].driver_rating_data.driver_rating = driver_rating;
}

// FUNCTION: 0x4a10d0
int get_driver_profile_driver_rating(void)
{
	return driver_profiles[get_current_driver_profile_index()].driver_rating_data.driver_rating;
}

// FUNCTION: 0x4a10f0
int get_driver_rating_level_percentage(void)
{
	int percentage;
	int driver_rating = get_driver_profile_driver_rating();
	int next_rating = driver_rating + 1;
	int range = driver_rating_points[next_rating] - driver_rating_points[driver_rating];
	int points = get_driver_profile_driver_rating_points() - driver_rating_points[driver_rating];

	if (points)
	{
		float progress = (float)points / (float)range;

		float_to_int((float)ceil(progress * 100.0f), &percentage);
	}
	else
		percentage = 0;
	return percentage;
}

// FUNCTION: 0x4a1170
int get_driver_rating_percentage(void)
{
	int driver_rating = get_driver_profile_driver_rating();
	int maximum = get_driver_rating_points(NUM_DRIVER_RATING_TYPES - 1);
	int percentage = ceil(get_driver_profile_driver_rating_points() * 100.0f / maximum);

	return CLAMP(percentage, 0, 100);
}

// FUNCTION: 0x4a11e0
int get_driver_rating_points(int driver_rating)
{
	return driver_rating_points[driver_rating];
}

// FUNCTION: 0x4a11f0
int get_competition_position_points(int position)
{
	if (position <= 3)
		return competition_position_points[position];
	return 0;
}

// FUNCTION: 0x4a1200
int get_challenge_trophy_points(int difficulty_level)
{
	return challenge_trophy_points[difficulty_level];
}

// FUNCTION: 0x4a1210
int get_competition_position_points_difference(int from, int to)
{
	return get_competition_position_points(to) - get_competition_position_points(from);
}

// FUNCTION: 0x4a1230
int get_challenge_trophy_points_difference(int from, int to)
{
	return get_challenge_trophy_points(to) - get_challenge_trophy_points(from);
}

// FUNCTION: 0x4a1250
int get_driver_rating_points_difference(int from, int to)
{
	return get_driver_rating_points(to) - get_driver_rating_points(from);
}

// FUNCTION: 0x4a1270
void set_driver_profile_driving_model(int driving_model)
{
	driver_profiles[get_current_driver_profile_index()].driving_model = driving_model;
}

// FUNCTION: 0x4a12a0
int get_driver_profile_driving_model(void)
{
	return driver_profiles[get_current_driver_profile_index()].driving_model;
}

// FUNCTION: 0x4a12c0
void set_driver_profile_pressure_sensitive_button_enabled(int player, int enabled)
{
	driver_profiles[get_current_driver_profile_index()].model_pressure_sensitive_button_enabled[player] = enabled;
}

// FUNCTION: 0x4a12f0
int get_driver_profile_pressure_sensitive_button_enabled(int player)
{
	return driver_profiles[get_current_driver_profile_index()].model_pressure_sensitive_button_enabled[player];
}

// FUNCTION: 0x4a1320
void set_driver_profile_automatic_gearbox_enabled(int enabled)
{
	driver_profiles[get_current_driver_profile_index()].model_automatic_gearbox_enabled = enabled;
}

// FUNCTION: 0x4a1350
int get_driver_profile_automatic_gearbox_enabled(void)
{
	return driver_profiles[get_current_driver_profile_index()].model_automatic_gearbox_enabled;
}

// FUNCTION: 0x4a1370
void set_driver_profile_traction_control_enabled(int enabled)
{
	driver_profiles[get_current_driver_profile_index()].model_traction_control_enabled = enabled;
}

// FUNCTION: 0x4a13a0
int get_driver_profile_traction_control_enabled(void)
{
	return driver_profiles[get_current_driver_profile_index()].model_traction_control_enabled;
}

// FUNCTION: 0x4a13c0
void set_driver_profile_anti_lock_brakes_enabled(int enabled)
{
	driver_profiles[get_current_driver_profile_index()].model_anti_lock_brakes_enabled = enabled;
}

// FUNCTION: 0x4a13f0
int get_driver_profile_anti_lock_brakes_enabled(void)
{
	return driver_profiles[get_current_driver_profile_index()].model_anti_lock_brakes_enabled;
}

// FUNCTION: 0x4a1410
void set_driver_profile_best_drifting_distance(float distance)
{
	driver_profiles[get_current_driver_profile_index()].best_drifting_distance = distance;
}

// FUNCTION: 0x4a1440
void set_driver_profile_best_wheel_spin_time(float time)
{
	driver_profiles[get_current_driver_profile_index()].best_wheel_spin_time = time;
}

// FUNCTION: 0x4a1470
void set_driver_profile_best_air_distance(float distance)
{
	driver_profiles[get_current_driver_profile_index()].best_air_distance = distance;
}

// FUNCTION: 0x4a14a0
float get_driver_profile_best_drifting_distance(void)
{
	return driver_profiles[get_current_driver_profile_index()].best_drifting_distance;
}

// FUNCTION: 0x4a14c0
float get_driver_profile_best_wheel_spin_time(void)
{
	return driver_profiles[get_current_driver_profile_index()].best_wheel_spin_time;
}

// FUNCTION: 0x4a14e0
float get_driver_profile_best_air_distance(void)
{
	return driver_profiles[get_current_driver_profile_index()].best_air_distance;
}

// FUNCTION: 0x4a1500
void set_driver_profile_skill_level(int skill_level)
{
	driver_profiles[get_current_driver_profile_index()].skill_level = skill_level;
}

// FUNCTION: 0x4a1530
int get_driver_profile_skill_level(void)
{
	return driver_profiles[get_current_driver_profile_index()].skill_level;
}

// FUNCTION: 0x4a1550
int get_game_skill_level(void)
{
	int control_type;
	int game_mode;

	if (get_attract_mode_running())
		return 2;
	control_type = get_gameflow_gameflow_type();
	game_mode = get_gameflow_ford_racing_type();
	if (control_type == 2 && game_mode == 1)
		return get_competition_difficulty_level();
	return get_driver_profile_skill_level();
}

// FUNCTION: 0x4a1590
void set_driver_profile_music_group_type(int music_group_type)
{
	driver_profiles[get_current_driver_profile_index()].music_group_type = music_group_type;
}

// FUNCTION: 0x4a15c0
int get_driver_profile_music_group_type(void)
{
	return driver_profiles[get_current_driver_profile_index()].music_group_type;
}

// FUNCTION: 0x4a15e0
void set_driver_profile_soundtrack_name(wchar_t *name)
{
	int profile_index = get_current_driver_profile_index();

	safe_swprintf(driver_profiles[profile_index].soundtrack_name, DRIVER_PROFILE_NAME_LENGTH, L"%s", name);
}

// FUNCTION: 0x4a1620
wchar_t * get_driver_profile_soundtrack_name(void)
{
	return driver_profiles[get_current_driver_profile_index()].soundtrack_name;
}

// FUNCTION: 0x4a1650
void set_driver_profile_volume(int volume_type, float volume)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].volumes[volume_type] = volume;
}

// FUNCTION: 0x4a16a0
float get_driver_profile_volume(int volume_type)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].volumes[volume_type];
	return 1.0f;
}

// FUNCTION: 0x4a16f0
void set_driver_profile_sound_output_type(int sound_output_type)
{
	get_current_driver_profile_index();
}

// FUNCTION: 0x4a1700
int get_driver_profile_sound_output_type(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].audio_output_type;
	return 0;
}

// FUNCTION: 0x4a1730
void set_driver_profile_controller_mapping_type(int player, int controller_mapping_type)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].controller_mapping_type[player] = controller_mapping_type;
}

// FUNCTION: 0x4a1770
int get_driver_profile_controller_mapping_type(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].controller_mapping_type[player];
	return 0;
}

// FUNCTION: 0x4a17b0
void set_driver_profile_controller_type(int player, int controller_type)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].controller_type[player] = controller_type;
}

// FUNCTION: 0x4a17f0
int get_driver_profile_controller_type(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].controller_type[player];
	return 0;
}

// FUNCTION: 0x4a1830
void set_driver_profile_device_guid(int player, GUID *guid)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	memcpy(&driver_profiles[profile_index].device_guid[player], guid, sizeof(GUID));
}

// FUNCTION: 0x4a1890
GUID *get_driver_profile_device_guid(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return &driver_profiles[profile_index].device_guid[player];
	return NULL;
}

// FUNCTION: 0x4a18d0
int assign_driver_profile_joysticks(void)
{
	int profile_index = get_current_driver_profile_index();
	int player;
	int all_assigned = 1;

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		for (player = 0; player < NUM_PROFILE_PLAYERS; player++)
			if (driver_profiles[profile_index].controller_type[player] != 1)
				if (!assign_joystick(player, &driver_profiles[profile_index].device_guid[player]))
				{
					reset_driver_profile_controller(player);
					all_assigned = 0;
				}
	return all_assigned;
}

// FUNCTION: 0x4a1950
void reset_driver_profile_controller(int player)
{
	GUID guid;
	int controller_mapping_type;

	set_driver_profile_controller_type(player, 1);
	if (get_user_defined_mapping_index(player) == -1)
	{
		if (player == 0)
			controller_mapping_type = 1;
		else
			controller_mapping_type = 2;
	}
	else
		controller_mapping_type = 6;
	set_driver_profile_controller_mapping_type(player, controller_mapping_type);
	memset(&guid, 0, sizeof(guid));
	set_driver_profile_device_guid(player, &guid);
	assign_joystick(player, NULL);
}

// FUNCTION: 0x4a19c0
void set_driver_profile_controller_vibration(int player, int enabled)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].controller_vibration[player] = enabled;
}

// FUNCTION: 0x4a1a00
int get_driver_profile_controller_vibration(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].controller_vibration[player];
	return 0;
}

// FUNCTION: 0x4a1a40
void set_driver_profile_force_feedback_enabled(int player, int enabled)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].force_feedback_enabled[player] = enabled;
}

// FUNCTION: 0x4a1a80
int get_driver_profile_force_feedback_enabled(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].force_feedback_enabled[player];
	return 0;
}

// FUNCTION: 0x4a1ac0
void set_driver_profile_combine_pedal_axis(int player, int enabled)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].combine_pedal_axis[player] = enabled;
}

// FUNCTION: 0x4a1b00
int get_driver_profile_combine_pedal_axis(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].combine_pedal_axis[player];
	return 0;
}

// FUNCTION: 0x4a1b40
void set_driver_profile_force_feedback_strength(int player, float strength)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].force_feedback_strength[player] = strength;
}

// FUNCTION: 0x4a1b90
float get_driver_profile_force_feedback_strength(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].force_feedback_strength[player];
	return 1.0f;
}

// FUNCTION: 0x4a1be0
void set_driver_profile_joystick_deadzone(int player, float deadzone)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].joystick_deadzone[player] = deadzone;
}

// FUNCTION: 0x4a1c30
float get_driver_profile_joystick_deadzone(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].joystick_deadzone[player];
	return 1.0f;
}

// FUNCTION: 0x4a1c80
void set_driver_profile_joystick_linearity(int player, float linearity)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].joystick_linearity[player] = linearity;
}

// FUNCTION: 0x4a1cd0
float get_driver_profile_joystick_linearity(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].joystick_linearity[player];
	return 1.0f;
}

// FUNCTION: 0x4a1d20
void set_driver_profile_steering_wheel_deadzone(int player, float deadzone)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].steering_wheel_deadzone[player] = deadzone;
}

// FUNCTION: 0x4a1d70
float get_driver_profile_steering_wheel_deadzone(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].steering_wheel_deadzone[player];
	return 1.0f;
}

// FUNCTION: 0x4a1dc0
void set_driver_profile_steering_wheel_linearity(int player, float linearity)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].steering_wheel_linearity[player] = linearity;
}

// FUNCTION: 0x4a1e10
float get_driver_profile_steering_wheel_linearity(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].steering_wheel_linearity[player];
	return 1.0f;
}

// FUNCTION: 0x4a1e60
void set_driver_profile_screen_mode(int screen_mode)
{
	game_settings.screen_mode_type = screen_mode;
}

// FUNCTION: 0x4a1e70
int get_driver_profile_screen_mode(void)
{
	return game_settings.screen_mode_type;
}

// FUNCTION: 0x4a1e80
void set_driver_profile_speed_units(int speed_units)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].speed_units = speed_units;
}

// FUNCTION: 0x4a1eb0
int get_driver_profile_speed_units(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].speed_units;
	return 0;
}

// FUNCTION: 0x4a1ee0
void set_driver_profile_mirror_enabled(int enabled)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].mirror_enabled = enabled;
}

// FUNCTION: 0x4a1f10
int get_driver_profile_mirror_enabled(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].mirror_enabled;
	return 0;
}

// FUNCTION: 0x4a1f40
void set_driver_profile_track_map_enabled(int enabled)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].track_map_enabled = enabled;
}

// FUNCTION: 0x4a1f70
int get_driver_profile_track_map_enabled(void)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].track_map_enabled;
	return 0;
}

// FUNCTION: 0x4a1fa0
void set_driver_profile_default_camera(int player, int camera_group)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index < 0 || profile_index >= NUM_DRIVER_PROFILES)
		return;
	driver_profiles[profile_index].default_camera[player] = camera_group;
}

// FUNCTION: 0x4a1fe0
int get_driver_profile_default_camera(int player)
{
	int profile_index = get_current_driver_profile_index();

	if (profile_index >= 0 && profile_index < NUM_DRIVER_PROFILES)
		return driver_profiles[profile_index].default_camera[player];
	return 0;
}

// FUNCTION: 0x4a2020
void set_driver_profile_screen_position_offset_x(int screen_position_offset_x)
{
	game_settings.screen_position_offset_x = screen_position_offset_x;
}

// FUNCTION: 0x4a2030
int get_driver_profile_screen_position_offset_x(void)
{
	return game_settings.screen_position_offset_x;
}

// FUNCTION: 0x4a2040
void set_driver_profile_screen_position_offset_y(int screen_position_offset_y)
{
	game_settings.screen_position_offset_y = screen_position_offset_y;
}

// FUNCTION: 0x4a2050
int get_driver_profile_screen_position_offset_y(void)
{
	return game_settings.screen_position_offset_y;
}

// FUNCTION: 0x4a2060
int *build_car_database_car_livery_array(void)
{
	int size = get_number_of_items_in_car_database() * sizeof(int);
	int *car_liveries = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_GAME_DATA), size, 0);
	LINKED_LIST_ELEMENT *element;

	memset(car_liveries, 0, size);
	for (element = get_car_database()->first_element; element; element = element->next)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

		car_liveries[(unsigned char)car->car_id] = car->liveries[0].type;
	}
	return car_liveries;
}

// FUNCTION: 0x4a20c0
void set_driver_profile_selected_car_livery(int player, int car_id, int car_livery_type)
{
	driver_profiles[get_current_driver_profile_index()].car_liveries[player][car_id] = car_livery_type;
}

// FUNCTION: 0x4a20f0
int get_driver_profile_selected_car_livery(int player, int car_id)
{
	return driver_profiles[get_current_driver_profile_index()].car_liveries[player][car_id];
}

// FUNCTION: 0x4a2120
int get_valid_car_livery_index_from_car_livery_type(DATABASE_CAR *car, int car_livery_type)
{
	int i;

	for (i = 0; i < (unsigned char)car->number_of_liveries && car_livery_type != car->liveries[i].type; i++)
		;
	return i;
}

// FUNCTION: 0x4a2150
void create_driver_rating_data(void)
{
	int profile_index;

	for (profile_index = 0; profile_index < NUM_DRIVER_PROFILES; profile_index++)
	{
		DRIVER_RATING_DATA *rating_data = &driver_profiles[profile_index].driver_rating_data;
		int num_challenges;
		int num_competitions;

		memset(rating_data, 0, sizeof(DRIVER_RATING_DATA));
		num_challenges = get_linked_list_number_of_elements(get_car_database());
		num_competitions = get_number_of_competitions() + 1;
		rating_data->num_challenges = num_challenges;
		rating_data->num_competitions = num_competitions;
		rating_data->challenge_results = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_GAME_DATA), num_challenges * sizeof(int), 0);
		rating_data->competition_results = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_GAME_DATA), num_competitions * sizeof(int), 0);
	}
}

// FUNCTION: 0x4a21f0
void reset_driver_rating_data(int profile_index)
{
	DRIVER_RATING_DATA *rating_data = &driver_profiles[profile_index].driver_rating_data;
	int *challenge_results = rating_data->challenge_results;
	int *competition_results = rating_data->competition_results;
	int num_challenges = rating_data->num_challenges;
	int num_competitions = rating_data->num_competitions;

	memset(rating_data, 0, sizeof(DRIVER_RATING_DATA));
	memset(challenge_results, 0, num_challenges * sizeof(int));
	memset(competition_results, 0, num_competitions * sizeof(int));
	rating_data->challenge_results = challenge_results;
	rating_data->competition_results = competition_results;
	rating_data->num_challenges = num_challenges;
	rating_data->num_competitions = num_competitions;
}

// FUNCTION: 0x4a2270
void destroy_driver_rating_data(void)
{
	int profile_index;

	for (profile_index = 0; profile_index < NUM_DRIVER_PROFILES; profile_index++)
	{
		DRIVER_RATING_DATA *rating_data = &driver_profiles[profile_index].driver_rating_data;

		safe_free(get_game_memory_pool(GAME_POOL_GAME_DATA), rating_data->challenge_results);
		safe_free(get_game_memory_pool(GAME_POOL_GAME_DATA), rating_data->competition_results);
		rating_data->competition_results = NULL;
		rating_data->challenge_results = NULL;
	}
}

// FUNCTION: 0x4a22d0
void update_driver_rating(void)
{
	int points = calculate_challenge_points();

	points += calculate_competition_points();
	set_driver_profile_driver_rating_points(points);
	set_driver_profile_driver_rating(calculate_driver_rating());
}

// FUNCTION: 0x4a22f0
void calculate_online_result(void)
{
	int local_index;
	int local_id;
	int reward;
	int i;

	reset_online_result();
	local_id = get_local_network_race_machine_id();
	number_of_online_standings = get_number_of_standings();
	online_results.number_of_opponents = 0;
	for (i = 0; i < number_of_online_standings; i++)
	{
		if (get_standing_id(i) == local_id)
		{
			online_results.old_ranking_points = get_standing_latency(i);
			local_index = i;
			online_results.position = get_standing_position(i);
		}
		online_standings[i].state = 0;
		online_standings[i].ranking_points = get_standing_latency(i);
		online_standings[i].position = get_standing_position(i);
	}
	online_results.race_points = 0;
	reward = 0;
	if (online_results.position > -1)
	{
		online_results.race_points = 1;
		for (i = 0; i < number_of_online_standings; i++)
			if (i != local_index && online_standings[i].ranking_points >= 0)
				if (online_results.position < online_standings[i].position || online_standings[i].position == -1)
				{
					int opponent = online_results.number_of_opponents;
					int difference;
					int level;

					online_results.race_points++;
					safe_wcscpy(online_results.opponents[opponent].name, ONLINE_NAME_LENGTH, get_standing_name(i));
					online_results.opponents[opponent].position = get_standing_position(i);
					online_results.opponents[opponent].ranking_points = get_standing_latency(i);
					difference = online_results.opponents[opponent].ranking_points - online_results.old_ranking_points;
					for (level = NUM_ONLINE_RANKING_LEVELS - 1; level >= 0 && difference < online_ranking_differences[level]; level--)
						;
					reward += online_ranking_rewards[level];
					online_results.opponents[opponent].reward = online_ranking_rewards[level];
					online_results.number_of_opponents++;
				}
		online_results.new_ranking_points = reward + (online_results.old_ranking_points + online_results.race_points);
		if (online_results.position >= 1 && online_results.position <= 3)
			increment_online_position_wins(online_results.position);
	}
	else
		online_results.new_ranking_points = online_results.old_ranking_points;
}

// FUNCTION: 0x4a2500
void reset_online_result(void)
{
	online_results.position = -1;
	online_results.race_points = 0;
	online_results.number_of_opponents = 0;
	online_results.old_ranking_points = 0;
	online_results.new_ranking_points = 0;
	memset(online_results.opponents, 0, sizeof(online_results.opponents));
}

// FUNCTION: 0x4a2540
int get_online_result_number_of_opponents(void)
{
	return online_results.number_of_opponents;
}

// FUNCTION: 0x4a2550
void get_online_result_opponent(int index, wchar_t *name, int *position, int *ranking_points, int *reward)
{
	safe_wcscpy(name, ONLINE_NAME_LENGTH, online_results.opponents[index].name);
	*position = online_results.opponents[index].position;
	*ranking_points = online_results.opponents[index].ranking_points;
	*reward = online_results.opponents[index].reward;
}

// FUNCTION: 0x4a25b0
int get_online_result_old_ranking_points(void)
{
	return online_results.old_ranking_points;
}

// FUNCTION: 0x4a25c0
int get_online_result_new_ranking_points(void)
{
	return online_results.new_ranking_points;
}

// FUNCTION: 0x4a25d0
int get_online_result_position(void)
{
	return online_results.position;
}

// FUNCTION: 0x4a25e0
int get_online_result_race_points(void)
{
	return online_results.race_points;
}

// FUNCTION: 0x4a25f0
int get_online_result_ranking_points_difference(void)
{
	return online_results.new_ranking_points - online_results.old_ranking_points;
}

// FUNCTION: 0x4a2600
DRIVER_RATING_DATA *get_driver_rating_data(void)
{
	return &driver_profiles[get_current_driver_profile_index()].driver_rating_data;
}

// FUNCTION: 0x4a2630
int calculate_challenge_points(void)
{
	DRIVER_RATING_DATA *rating_data = get_driver_rating_data();
	int points = 0;
	int i;

	for (i = 0; i < rating_data->num_challenges; i++)
		points += challenge_trophy_points[rating_data->challenge_results[i]];
	return points;
}

// FUNCTION: 0x4a2670
int calculate_competition_points(void)
{
	DRIVER_RATING_DATA *rating_data = get_driver_rating_data();
	int points = 0;
	int i;

	for (i = 1; i < rating_data->num_competitions; i++)
		points += competition_position_points[rating_data->competition_results[i]];
	return points;
}

// FUNCTION: 0x4a26b0
int calculate_driver_rating(void)
{
	DRIVER_RATING_DATA *rating_data = get_driver_rating_data();
	int points = get_driver_profile_driver_rating_points();

	if (points >= driver_rating_points[6])
		return 6;
	if (points >= driver_rating_points[5])
		return 5;
	if (points >= driver_rating_points[4])
		return 4;
	if (points >= driver_rating_points[3])
		return 3;
	if (points >= driver_rating_points[2])
		return 2;
	return 1;
}

// FUNCTION: 0x4a2710
void set_competition_result(int competition, int position)
{
	DRIVER_RATING_DATA *rating_data = get_driver_rating_data();
	int old_position = get_competition_result(competition);

	if (old_position == 0 || position < old_position)
		rating_data->competition_results[competition] = position;
}

// FUNCTION: 0x4a2740
int get_competition_result(int competition)
{
	return get_driver_rating_data()->competition_results[competition];
}

// FUNCTION: 0x4a2750
void set_challenge_result(int challenge, int difficulty_level)
{
	DRIVER_RATING_DATA *rating_data = get_driver_rating_data();

	if (challenge_trophy_points[difficulty_level] > challenge_trophy_points[get_challenge_result(challenge)])
		rating_data->challenge_results[challenge] = difficulty_level;
}

// FUNCTION: 0x4a2790
int get_challenge_result(int challenge)
{
	return get_driver_rating_data()->challenge_results[challenge];
}

// FUNCTION: 0x4a27a0
int get_number_of_challenges_won(int difficulty_level)
{
	int number = 0;
	int number_of_cars = get_linked_list_number_of_elements(get_car_database());
	int i;

	for (i = 0; i < number_of_cars; i++)
		if (get_challenge_result(i) >= difficulty_level)
			number++;
	return number;
}

// FUNCTION: 0x4a27e0
void increment_online_position_wins(int position)
{
	get_driver_rating_data()->online_position_wins[position - 1]++;
}

// FUNCTION: 0x4a27f0
int get_online_position_wins(int position)
{
	return get_driver_rating_data()->online_position_wins[position - 1];
}

// FUNCTION: 0x4a2830
char *get_reward_filename(int reward_type, int index)
{
	char *filename = NULL;

	switch (reward_type)
	{
		case 1:
		case 6:
			filename = ((DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1))->name;
			break;
		case 4:
			filename = ((DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), index) + 1))->cup_filename;
			break;
		case 2:
			filename = ((DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), index) + 1))->challenge_filename;
			break;
		case 9:
			filename = challenge_theme_info[index].icon_filename;
			break;
		case 10:
		{
			LINKED_LIST_ELEMENT *element = get_car_database()->first_element;
			int number = 0;

			while (element)
			{
				filename = (char *)(element + 1);
				if (((DATABASE_CAR *)filename)->challenge_theme_type)
					number++;
				if (number == index)
					break;
				element = element->next;
			}
			filename = ((DATABASE_CAR *)filename)->token_filename;
			break;
		}
		case 12:
			filename = challenge_trophy_type_names[index];
			break;
		default:
#line 3982 "\fr3\source\gamedata\gd_funcs.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Item type %d is not supported", reward_type);
			break;
	}
	return filename;
}

// FUNCTION: 0x4a2910
int check_result_improved(void)
{
	int improved = 0;

	if (get_gameflow_ford_racing_type() == 2)
	{
		if (*get_gameflow_race_results_ptr())
		{
			int skill_level = get_driver_profile_skill_level();

			if (skill_level > get_challenge_result(get_gameflow_current_car_element(0)->element_id))
				improved = 1;
		}
	}
	else
	{
		int position = get_competition_table_position(0);
		int old_position = get_competition_result(get_current_competition()->id);

		if (position <= 3 && (position < old_position || old_position == 0))
			improved = 1;
	}
	return improved;
}
