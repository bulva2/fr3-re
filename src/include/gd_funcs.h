/* \fr3\source\gamedata\gd_funcs.c: the game's settings and the driver profiles. Header name is ours. */
#ifndef GD_FUNCS_H
#define GD_FUNCS_H

#include <guid.h>

#define NUM_DRIVER_PROFILES 3
#define NUM_PROFILE_PLAYERS 2
#define NUM_PROFILE_ITEMS 5
#define NUM_PROFILE_VOLUMES 6
#define DRIVER_PROFILE_NAME_LENGTH 32
#define ONLINE_NAME_LENGTH 16
#define MAX_ONLINE_RESULTS 6
#define HIGHSCORE_TRACK_SIZE 600

typedef struct GAME_SETTINGS_STRUCT
{
	int current_driver_profile;
	int screen_mode_type;
	int screen_position_offset_x;
	int screen_position_offset_y;
} GAME_SETTINGS;

typedef struct DRIVER_RATING_DATA_STRUCT
{
	int *competition_results;			/* the best position in each competition */
	int *challenge_results;				/* the best difficulty level at which each car's challenge was won */
	int num_challenges;
	int num_competitions;
	int points;
	int driver_rating;
	int online_ranking_points;
	int online_position_wins[3];
} DRIVER_RATING_DATA;

typedef struct DRIVER_PROFILE_STRUCT
{
	int autosave_enabled;
	unsigned char cheat_flag;
	unsigned char multiplayer_catchup_flag;
	wchar_t name[DRIVER_PROFILE_NAME_LENGTH];
	wchar_t high_score_name[DRIVER_PROFILE_NAME_LENGTH];
	int skill_level;
	int item_used_before[NUM_PROFILE_ITEMS];
	float best_drifting_distance;
	float best_wheel_spin_time;
	float best_air_distance;
	DRIVER_RATING_DATA driver_rating_data;
	int driving_model;
	int model_traction_control_enabled;
	int model_anti_lock_brakes_enabled;
	int model_automatic_gearbox_enabled;
	int mirror_enabled;
	int track_map_enabled;
	int default_camera[NUM_PROFILE_PLAYERS];
	int speed_units;
	int *car_liveries[NUM_PROFILE_PLAYERS];		/* the livery type each player chose for each car */
	int audio_output_type;
	float volumes[NUM_PROFILE_VOLUMES];
	int music_group_type;
	wchar_t soundtrack_name[DRIVER_PROFILE_NAME_LENGTH];
	int combine_pedal_axis[NUM_PROFILE_PLAYERS];
	int controller_vibration[NUM_PROFILE_PLAYERS];
	int force_feedback_enabled[NUM_PROFILE_PLAYERS];
	int model_pressure_sensitive_button_enabled[NUM_PROFILE_PLAYERS];
	float joystick_deadzone[NUM_PROFILE_PLAYERS];
	float joystick_linearity[NUM_PROFILE_PLAYERS];
	float steering_wheel_deadzone[NUM_PROFILE_PLAYERS];
	float force_feedback_strength[NUM_PROFILE_PLAYERS];
	float steering_wheel_linearity[NUM_PROFILE_PLAYERS];
	void *high_score_database;
	int controller_type[NUM_PROFILE_PLAYERS];
	int controller_mapping_type[NUM_PROFILE_PLAYERS];
	GUID device_guid[NUM_PROFILE_PLAYERS];
} DRIVER_PROFILE;

typedef struct ONLINE_OPPONENT_STRUCT
{
	wchar_t name[ONLINE_NAME_LENGTH];
	int position;
	int ranking_points;
	int reward;
} ONLINE_OPPONENT;

typedef struct ONLINE_RESULT_STRUCT
{
	int position;
	int race_points;
	int number_of_opponents;
	int old_ranking_points;
	int new_ranking_points;
	ONLINE_OPPONENT opponents[MAX_ONLINE_RESULTS];
} ONLINE_RESULT;

extern void initialise_game_data(void);
extern void add_game_data_to_save_list(void);
extern void set_game_data_to_default_values(void);
extern void set_driver_profile_to_default_values(int profile_index);
extern void deinitialise_game_data(void);
extern void *get_driver_profile_high_score_database(int profile_index);
extern void set_driver_profile_high_score_database(int profile_index, void *high_score_database);
extern void set_driver_profile_item_used_before(int item, int used);
extern int get_driver_profile_item_used_before(int item);
extern void set_driver_profile_cheat_flag(int profile_index, unsigned char flag);
extern int get_driver_profile_cheat_flag(int profile_index);
extern void set_driver_profile_multiplayer_catchup_flag(int profile_index, unsigned char flag);
extern int get_driver_profile_multiplayer_catchup_flag(int profile_index);
extern int get_driver_profile_used_flag(int profile_index);
extern void set_current_driver_profile_index(int profile_index);
extern int get_current_driver_profile_index(void);
extern int get_current_driver_profile_valid(void);
extern void set_autosave_enabled(int enabled);
extern int get_autosave_enabled(void);
extern void set_driver_profile_name(int profile_index, wchar_t *name);
extern wchar_t *get_driver_profile_name(int profile_index);
extern void set_driver_profile_high_score_name(wchar_t *name);
extern wchar_t * get_driver_profile_high_score_name(void);
extern void set_driver_profile_driver_rating_points(int points);
extern int get_driver_profile_driver_rating_points(void);
extern void set_driver_profile_driver_rating(int driver_rating);
extern int get_driver_profile_driver_rating(void);
extern int get_driver_rating_level_percentage(void);
extern int get_driver_rating_percentage(void);
extern int get_driver_rating_points(int driver_rating);
extern int get_competition_position_points(int position);
extern int get_challenge_trophy_points(int difficulty_level);
extern int get_competition_position_points_difference(int from, int to);
extern int get_challenge_trophy_points_difference(int from, int to);
extern int get_driver_rating_points_difference(int from, int to);
extern void set_driver_profile_driving_model(int driving_model);
extern int get_driver_profile_driving_model(void);
extern void set_driver_profile_pressure_sensitive_button_enabled(int player, int enabled);
extern int get_driver_profile_pressure_sensitive_button_enabled(int player);
extern void set_driver_profile_automatic_gearbox_enabled(int enabled);
extern int get_driver_profile_automatic_gearbox_enabled(void);
extern void set_driver_profile_traction_control_enabled(int enabled);
extern int get_driver_profile_traction_control_enabled(void);
extern void set_driver_profile_anti_lock_brakes_enabled(int enabled);
extern int get_driver_profile_anti_lock_brakes_enabled(void);
extern void set_driver_profile_best_drifting_distance(float distance);
extern void set_driver_profile_best_wheel_spin_time(float time);
extern void set_driver_profile_best_air_distance(float distance);
extern float get_driver_profile_best_drifting_distance(void);
extern float get_driver_profile_best_wheel_spin_time(void);
extern float get_driver_profile_best_air_distance(void);
extern void set_driver_profile_skill_level(int skill_level);
extern int get_driver_profile_skill_level(void);
extern int get_game_skill_level(void);
extern void set_driver_profile_music_group_type(int music_group_type);
extern int get_driver_profile_music_group_type(void);
extern void set_driver_profile_soundtrack_name(wchar_t *name);
extern wchar_t * get_driver_profile_soundtrack_name(void);
extern void set_driver_profile_volume(int volume_type, float volume);
extern float get_driver_profile_volume(int volume_type);
extern void set_driver_profile_sound_output_type(int sound_output_type);
extern int get_driver_profile_sound_output_type(void);
extern void set_driver_profile_controller_mapping_type(int player, int controller_mapping_type);
extern int get_driver_profile_controller_mapping_type(int player);
extern void set_driver_profile_controller_type(int player, int controller_type);
extern int get_driver_profile_controller_type(int player);
extern void set_driver_profile_device_guid(int player, GUID *guid);
extern GUID *get_driver_profile_device_guid(int player);
extern int assign_driver_profile_joysticks(void);
extern void reset_driver_profile_controller(int player);
extern void set_driver_profile_controller_vibration(int player, int enabled);
extern int get_driver_profile_controller_vibration(int player);
extern void set_driver_profile_force_feedback_enabled(int player, int enabled);
extern int get_driver_profile_force_feedback_enabled(int player);
extern void set_driver_profile_combine_pedal_axis(int player, int enabled);
extern int get_driver_profile_combine_pedal_axis(int player);
extern void set_driver_profile_force_feedback_strength(int player, float strength);
extern float get_driver_profile_force_feedback_strength(int player);
extern void set_driver_profile_joystick_deadzone(int player, float deadzone);
extern float get_driver_profile_joystick_deadzone(int player);
extern void set_driver_profile_joystick_linearity(int player, float linearity);
extern float get_driver_profile_joystick_linearity(int player);
extern void set_driver_profile_steering_wheel_deadzone(int player, float deadzone);
extern float get_driver_profile_steering_wheel_deadzone(int player);
extern void set_driver_profile_steering_wheel_linearity(int player, float linearity);
extern float get_driver_profile_steering_wheel_linearity(int player);
extern void set_driver_profile_screen_mode(int screen_mode);
extern int get_driver_profile_screen_mode(void);
extern void set_driver_profile_speed_units(int speed_units);
extern int get_driver_profile_speed_units(void);
extern void set_driver_profile_mirror_enabled(int enabled);
extern int get_driver_profile_mirror_enabled(void);
extern void set_driver_profile_track_map_enabled(int enabled);
extern int get_driver_profile_track_map_enabled(void);
extern void set_driver_profile_default_camera(int player, int camera_group);
extern int get_driver_profile_default_camera(int player);
extern void set_driver_profile_screen_position_offset_x(int screen_position_offset_x);
extern int get_driver_profile_screen_position_offset_x(void);
extern void set_driver_profile_screen_position_offset_y(int screen_position_offset_y);
extern int get_driver_profile_screen_position_offset_y(void);
extern int *build_car_database_car_livery_array(void);
extern void set_driver_profile_selected_car_livery(int player, int car_id, int car_livery_type);
extern int get_driver_profile_selected_car_livery(int player, int car_id);
extern int get_valid_car_livery_index_from_car_livery_type(struct DATABASE_CAR_STRUCT *car, int car_livery_type);
extern void create_driver_rating_data(void);
extern void reset_driver_rating_data(int profile_index);
extern void destroy_driver_rating_data(void);
extern void update_driver_rating(void);
extern void calculate_online_result(void);
extern void reset_online_result(void);
extern int get_online_result_number_of_opponents(void);
extern void get_online_result_opponent(int index, wchar_t *name, int *position, int *ranking_points, int *reward);
extern int get_online_result_old_ranking_points(void);
extern int get_online_result_new_ranking_points(void);
extern int get_online_result_position(void);
extern int get_online_result_race_points(void);
extern int get_online_result_ranking_points_difference(void);
extern DRIVER_RATING_DATA *get_driver_rating_data(void);
extern int calculate_challenge_points(void);
extern int calculate_competition_points(void);
extern int calculate_driver_rating(void);
extern void set_competition_result(int competition, int position);
extern int get_competition_result(int competition);
extern void set_challenge_result(int challenge, int difficulty_level);
extern int get_challenge_result(int challenge);
extern int get_number_of_challenges_won(int difficulty_level);
extern void increment_online_position_wins(int position);
extern int get_online_position_wins(int position);
extern char *get_reward_filename(int reward_type, int index);
extern int check_result_improved(void);

#endif
