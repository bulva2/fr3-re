/* \fr3\source\game\gf_intrp.c: what each UI screen hands back to the game flow (FR2's UI_DATA_OUTPUT_STRUCT) is applied here.
   Function names from the error strings and FR2; the line numbers in the errors are the original's. */

#include <string.h>
#include <math.h>

#include <as_spch.h>
#include <db_game.h>
#include <db_track.h>
#include <debug.h>
#include <entity.h>
#include <gametype.h>
#include <gamepool.h>
#include <gd_funcs.h>
#include <gf_extrn.h>
#include <gf_funcs.h>
#include <joystick.h>
#include <linklist.h>
#include <netgame.h>
#include <network.h>
#include <safestr.h>
#include <soundgrp.h>
#include <soundtrk.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <wstring.h>

#include "../database/db_car.h"

#define NAME_LENGTH 32

#define GAMEFLOW_STAGE_RACE_EXIT 6
#define GAMEFLOW_STAGE_NEXT_ROUND 11
#define GAMEFLOW_STAGE_QUICKRACE 14
#define GAMEFLOW_STAGE_UI 24
#define GAMEFLOW_STAGE_RACE_REPLAY 25

#define MODULE_MOVE_TYPE_FORWARDS 2

#define GAMEFLOW_TYPE_FORD_RACING 2
#define GAMEFLOW_TYPE_MULTIPLAYER 3
#define GAMEFLOW_TYPE_OPTIONS 4
#define GAMEFLOW_TYPE_NETWORK 6

#define RACE_END_OPTION_TYPE_VIEW_REPLAY 1
#define RACE_END_OPTION_TYPE_RETRY 2
#define RACE_END_OPTION_TYPE_SELECT_NEW 3
#define RACE_END_OPTION_TYPE_EXIT 4

#define PAUSE_OPTION_TYPE_RESUME 1
#define PAUSE_OPTION_TYPE_RESTART 2
#define PAUSE_OPTION_TYPE_RULES 3
#define PAUSE_OPTION_TYPE_OPTIONS 4
#define PAUSE_OPTION_TYPE_RETIRE 5

/* see race_state_type_names */
#define RACE_STATE_TYPE_RUNNING 3
#define RACE_STATE_TYPE_WAITING_TO_START 6

#define CONTROLLER_TYPE_KEYBOARD 1
#define CONTROLLER_TYPE_JOYSTICK 2
#define CONTROLLER_TYPE_STEERING_WHEEL 3

/* see VOLUME_OPTIONS in snd_init.h */
#define VOLUME_OPTION_MUSIC_INGAME 2
#define VOLUME_OPTION_MUSIC_FRONTEND 3
#define VOLUME_OPTION_SOUND_EFFECTS 4
#define VOLUME_OPTION_SPEECH 5

#define NETWORK_ROLE_SERVER 1
#define NETWORK_ROLE_CLIENT 2

#define MEMORY_POOL_GAME 0x46

/* FR2's UI_OPTION_TYPES, in alphabetical order there; the ones FR3 added have our names */
enum
{
	UI_OPTION_INVALID,
	UI_OPTION_SOUND_VOLUME_1,
	UI_OPTION_CAR_SELECT_PLAYER_1,
	UI_OPTION_CAR_SELECT_PLAYER_2,
	UI_OPTION_CHALLENGE_THEME,
	UI_OPTION_CHALLENGE_SERIES,
	UI_OPTION_COLLECTION_MODE,
	UI_OPTION_COMPETITION,
	UI_OPTION_CONTROLLER_CALIBRATE,
	UI_OPTION_CONTROLLER_COMBINE_PEDAL_AXIS,
	UI_OPTION_CONTROLLER_DEADZONE,
	UI_OPTION_CONTROLLER_DEVICE,
	UI_OPTION_CONTROLLER_FORCE_FEEDBACK_ENABLED,
	UI_OPTION_CONTROLLER_FORCE_FEEDBACK_STRENGTH,
	UI_OPTION_CONTROLLER_LINEARITY,
	UI_OPTION_CONTROLLER_MAPPING,
	UI_OPTION_CONTROLLER_MODEL_PRESSURE_SENSITIVE_BUTTON_ENABLED,
	UI_OPTION_CONTROLLER_OPTIONS_PLAYER_INDEX,
	UI_OPTION_CONTROLLER_STEERING_WHEEL_SETTINGS,
	UI_OPTION_CONTROLLER_TYPE,
	UI_OPTION_CONTROLLER_VIBRATION,
	UI_OPTION_DEFAULT_CAMERA,
	UI_OPTION_DRIVER_DETAILS,
	UI_OPTION_DRIVER_PROFILE_NAME,
	UI_OPTION_DRIVER_PROFILE_SCREEN,
	UI_OPTION_DRIVER_PROFILE_SELECT,
	UI_OPTION_FORD_RACING_TYPE,
	UI_OPTION_GAMEFLOW,
	UI_OPTION_GAME_OPTION_DIFFICULTY_LEVEL,
	UI_OPTION_GAME_OPTION_DRIVING_MODEL,
	UI_OPTION_GAME_OPTION_MODEL_AUTOMATIC_GEARBOX_ENABLED,
	UI_OPTION_GAME_OPTION_MODEL_TRACTION_CONTROL_ENABLED,
	UI_OPTION_GAME_OPTION_MODEL_ANTI_LOCK_BRAKES_ENABLED,
	UI_OPTION_GAME_OPTION_AUTOSAVE,
	UI_OPTION_LANGUAGE,
	UI_OPTION_MIRROR_ENABLED,
	UI_OPTION_MULTIPLAYER_MODE,
	UI_OPTION_NET_LOBBY_ALTER_SETTINGS,
	UI_OPTION_NET_LOBBY_CAR_SELECT,
	UI_OPTION_NET_MENU_CREATE,
	UI_OPTION_NET_MENU_SEARCH,
	UI_OPTION_NET_MENU_ENTER_SERVER,
	UI_OPTION_NET_LOBBY_READY,
	UI_OPTION_NET_SETTINGS_CHANGED,
	UI_OPTION_NET_QUICK_MATCH,
	UI_OPTION_ROUND_END_EXIT,
	UI_OPTION_ROUND_END_CONTINUE,
	UI_OPTION_ROUND_END_SAVE,
	UI_OPTION_OPTIONS,
	UI_OPTION_PAUSE_OPTIONS,
	UI_OPTION_POSITION_SCREEN,
	UI_OPTION_RACE_END,
	UI_OPTION_RACE_OPTION_NUMBER_OF_LAPS,
	UI_OPTION_RACE_OPTION_NUMBER_OF_OPPONENTS,
	UI_OPTION_RACE_OPTION_OPPONENT_CAR_TYPE,
	UI_OPTION_ROUND_END_RESTART_COMPETITION,
	UI_OPTION_SOUND_FX_VOLUME,
	UI_OPTION_SOUND_MUSIC_GROUP,
	UI_OPTION_SOUND_INGAME_MUSIC_VOLUME,
	UI_OPTION_SOUND_MENU_MUSIC_VOLUME,
	UI_OPTION_SOUND_OUTPUT_TYPE,
	UI_OPTION_SOUND_SOUNDTRACK,
	UI_OPTION_SOUND_VOICES_VOLUME,
	UI_OPTION_SCREEN_MODE,
	UI_OPTION_SCREEN_POSITION_X,
	UI_OPTION_SCREEN_POSITION_Y,
	UI_OPTION_SPEED_UNITS,
	UI_OPTION_TRACK_MAP,
	UI_OPTION_TRACK_SELECT,
	UI_OPTION_UNLOCKING_CHOICE,
	UI_OPTION_ROUND_END_VIEW_REPLAY
};

extern void reset_gameloop(void);
extern void set_goal_selection(int reward);
extern void exit_race_to_frontend(void);
extern void start_save(void);
extern void update_gameflow_current_stage(int stage, int ui_module, int ui_module_move_type);
extern void set_gameflow_gameflow_type(int gameflow_type);
extern void set_gameflow_ford_racing_type(int ford_racing_type);
extern void set_race_setup_track_name(RACE_SETUP *setup, char *track_name);
extern void set_race_setup_gameplay_type(RACE_SETUP *setup, int game_type);
extern void set_race_setup_number_of_laps(RACE_SETUP *setup, int laps);
extern void reset_race_setup(RACE_SETUP *setup);
extern RACE_PARTICIPANT *add_race_setup_participant(RACE_SETUP *setup, char *car_name, int a, int b, int c);
extern void set_race_participant_car_livery_type(RACE_PARTICIPANT *participant, int car_livery_type);
extern void add_race_setup_opponents(RACE_SETUP *setup, int ai_drivers, int opponent_car_type);
extern void load_race_setup_script(RACE_SETUP *setup, char *filename, int x);
extern void set_competition_player_car(DATABASE_CAR *car);
extern void set_competition_player_car_livery(int livery);
extern int get_competition_setup_valid(void);
extern int get_competition_current_comp_id(void);
extern int competition_has_more_stages(void);
extern void set_up_competition(void);
extern void set_up_competition_race(void);
extern void initialise_language_database(int language);
extern void deinitialise_language_database(void);
extern void call_gameplay_end_race_function(void);
extern void set_track_database_highscores(int profile_index);
extern void set_application_volumes(void);
extern int pause_music_track(void);
extern int get_user_defined_mapping_index(int player);
extern int get_joystick_list_count(void);
extern GUID *get_joystick_list_guid(int index);
extern void debug_printf(const char *format, ...);
extern void set_hud_rear_view_mirror_state(int mirror_enabled);
extern void set_hud_speed_units(int speed_units);
extern void set_local_network_race_machine_car(int a, int b);
extern void set_local_network_race_machine_state(int state);
extern NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void reset_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern void start_network_race(void);
extern void set_network_race_session(NETWORK_SESSION *session);
extern void set_network_race_search(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void update_network_race_settings(void);
extern void set_network_race_machine_car(int a, int b, NETWORK_RACE_MACHINE *machine);
extern void send_invalidate_network_race_participants(void);
extern void join_network_race_session(int a);

static void interpret_ui_car_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_track_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_collection_mode_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_challenge_series_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_competition_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_end_of_round_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_start_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_language_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_file_screen_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_ford_racing_screen_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_game_flow_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_game_flow_multiplayer_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_instructions_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_race_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_race_end_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_race_results_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_high_score_name_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_rewards_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_pause_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_driver_details_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_driver_profile_name_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_driver_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_audio_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_display_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_game_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_controls_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_controls_player_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_options_steering_wheel_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_net_menu_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_net_quick_match_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_net_settings_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);
static void interpret_ui_net_lobby_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr);

// FUNCTION: 0x49cbe0
void interpret_ui_output(int ui_module_id)
{
	UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr;

	ui_data_output_ptr = &gameflow->ui_data_output;
	if (ui_module_id == ui_data_output_ptr->ui_module_id)
	{
		switch (ui_data_output_ptr->ui_module_id)
		{
			case UI_MODULE_CAR_SELECT:
			case UI_MODULE_COMPETITION_CAR_SELECT:
			case UI_MODULE_NET_CAR_SELECT:
				interpret_ui_car_select_data(ui_data_output_ptr);
				break;

			case UI_MODULE_CHALLENGE_SELECT:
				interpret_ui_challenge_series_data(ui_data_output_ptr);
				break;

			case UI_MODULE_COLLECTION_MODE:
			case UI_MODULE_MULTIPLAYER_MODE:
				interpret_ui_collection_mode_data(ui_data_output_ptr);
				break;

			case UI_MODULE_COMPETITION_SELECT:
				interpret_ui_competition_select_data(ui_data_output_ptr);
				break;

			case UI_MODULE_DRIVER_NAME_ENTRY:
				interpret_ui_driver_profile_name_data(ui_data_output_ptr);
				break;

			case UI_MODULE_DRIVER_DETAILS:
				interpret_ui_driver_details_data(ui_data_output_ptr);
				break;

			case UI_MODULE_DRIVER_SELECT:
				interpret_ui_driver_select_data(ui_data_output_ptr);
				break;

			case UI_MODULE_DRIVER_SETTINGS:
			case UI_MODULE_OPTIONS_GAME:
				interpret_ui_options_game_data(ui_data_output_ptr);
				break;

			case UI_MODULE_FILE_LOAD:
			case UI_MODULE_FILE_LOAD_AT_BOOTUP:
				interpret_ui_file_screen_data(ui_data_output_ptr);
				break;

			case UI_MODULE_GAME_FLOW:
				interpret_ui_game_flow_data(ui_data_output_ptr);
				break;

			case UI_MODULE_GAME_FLOW_MULTIPLAYER:
				interpret_ui_game_flow_multiplayer_data(ui_data_output_ptr);
				break;

			case UI_MODULE_HIGH_SCORE_NAME_ENTRY:
				interpret_ui_high_score_name_data(ui_data_output_ptr);
				break;

			case UI_MODULE_INSTRUCTIONS:
				interpret_ui_instructions_data(ui_data_output_ptr);
				break;

			case UI_MODULE_LANGUAGE:
				interpret_ui_language_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS:
				interpret_ui_options_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS_AUDIO:
				interpret_ui_options_audio_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG:
			case UI_MODULE_OPTIONS_CONTROLS_TYPE:
				interpret_ui_options_controls_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS_CONTROLS_PLAYER:
				interpret_ui_options_controls_player_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL:
				interpret_ui_options_steering_wheel_data(ui_data_output_ptr);
				break;

			case UI_MODULE_OPTIONS_DISPLAY:
				interpret_ui_options_display_data(ui_data_output_ptr);
				break;

			case UI_MODULE_PAUSE_OPTIONS_PLAYER_1:
			case UI_MODULE_PAUSE_OPTIONS_PLAYER_2:
				interpret_ui_pause_options_data(ui_data_output_ptr);
				break;

			case UI_MODULE_RACE_END:
				interpret_ui_race_end_data(ui_data_output_ptr);
				break;

			case UI_MODULE_RACE_OPTIONS:
				interpret_ui_race_options_data(ui_data_output_ptr);
				break;

			case UI_MODULE_RACE_RESULTS:
				interpret_ui_race_results_data(ui_data_output_ptr);
				break;

			case UI_MODULE_REWARDS:
				interpret_ui_rewards_data(ui_data_output_ptr);
				break;

			case UI_MODULE_SINGLEPLAYER_MODE:
				interpret_ui_ford_racing_screen_data(ui_data_output_ptr);
				break;

			case UI_MODULE_START:
				interpret_ui_start_data(ui_data_output_ptr);
				break;

			case UI_MODULE_TRACK_SELECT:
				interpret_ui_track_select_data(ui_data_output_ptr);
				break;

			case UI_MODULE_NET_ALTER_SETTINGS:
			case UI_MODULE_NET_CREATE:
				interpret_ui_net_settings_data(ui_data_output_ptr);
				break;

			case UI_MODULE_NET_QUICK_MATCH:
				interpret_ui_net_quick_match_data(ui_data_output_ptr);
				break;

			case UI_MODULE_NET_GAMES:
			case UI_MODULE_NET_MENU:
				interpret_ui_net_menu_data(ui_data_output_ptr);
				break;

			case UI_MODULE_NET_LOBBY:
				interpret_ui_net_lobby_data(ui_data_output_ptr);
				break;

			case UI_MODULE_END_OF_ROUND:
				interpret_ui_end_of_round_data(ui_data_output_ptr);
				break;

			case UI_MODULE_COLLECTION_STATUS:
			case UI_MODULE_COMPETITION_DESCRIPTION:
			case UI_MODULE_DRIVER_RATING:
			case UI_MODULE_DRIVER_RECORDS:
			case UI_MODULE_DRIVER_STATS:
			case UI_MODULE_FILE_AUTOSAVE:
			case UI_MODULE_FILE_SAVE:
			case UI_MODULE_HIGH_SCORE_TABLE:
			case UI_MODULE_NET_SEARCH:
			case UI_MODULE_NET_POSITIONS:
			case UI_MODULE_NET_QUICK_SEARCH:
			case UI_MODULE_NET_OPTI_SEARCH_SETTINGS:
			case UI_MODULE_NET_OPTI_SEARCH:
			case UI_MODULE_NET_OPTI_MATCH_LIST:
			case UI_MODULE_NET_CONNECTING_TO_SERVER:
			case UI_MODULE_OPTIONS_CONTROLS_CALIBRATION:
			case UI_MODULE_OPTIONS_CREDITS:
			case UI_MODULE_PAUSE_INSTRUCTIONS:
			case UI_MODULE_SCREEN_FREQUENCY:
			case UI_MODULE_TROPHY_COLLECTION:
			case UI_MODULE_ROUND_INTRO:
			case UI_MODULE_COMPETITION_INTRO:
			case UI_MODULE_ROUND_RESULTS:
			case UI_MODULE_COMPETITION_STATUS:
			case UI_MODULE_COMPETITION_RESULTS:
			case UI_MODULE_END_OF_COMPETITION_SEQUENCE:
			case UI_MODULE_END_OF_ALL_COMPETITIONS:
			case UI_MODULE_DRIVERP_HIGH_SCORES:
			case UI_MODULE_ENTER_GAME_SERVER:
				break;

			default:
#line 572 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown ui_module_id %d", ui_data_output_ptr->ui_module_id);
				break;
		}
	}
}

// FUNCTION: 0x49cda0
static void interpret_ui_car_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_CAR *car_data;
	RACE_SETUP *race_setup_ptr;
	RACE_PARTICIPANT *participant;
	int car_livery_type;
	int data_item_index;

	race_setup_ptr = get_gameflow_next_race_setup();
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_CAR_SELECT_PLAYER_1:
				list_element = (LINKED_LIST_ELEMENT *)get_ui_data_item_int(ui_data_item);
				set_gameflow_current_car_element(list_element, 0);
				car_data = (DATABASE_CAR *)(list_element + 1);
				car_livery_type = get_gameflow_selected_player_livery(0);
				if (ui_data_output_ptr->ui_module_id == UI_MODULE_NET_CAR_SELECT)
					set_local_network_race_machine_car(car_data->car_id, car_livery_type);
				else
				{
					participant = add_race_setup_participant(race_setup_ptr, car_data->name, 5, 0, 0);
					set_race_participant_car_livery_type(participant, car_livery_type);
					if (ui_data_output_ptr->ui_module_id == UI_MODULE_COMPETITION_CAR_SELECT)
					{
						set_competition_player_car(car_data);
						set_competition_player_car_livery(car_livery_type);
					}
				}
				break;

			case UI_OPTION_CAR_SELECT_PLAYER_2:
				list_element = (LINKED_LIST_ELEMENT *)get_ui_data_item_int(ui_data_item);
				set_gameflow_current_car_element(list_element, 1);
				car_data = (DATABASE_CAR *)(list_element + 1);
				participant = add_race_setup_participant(race_setup_ptr, car_data->name, 5, 1, 1);
				set_race_participant_car_livery_type(participant, get_gameflow_selected_player_livery(1));
				break;

			default:
#line 742 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_car_select_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49cee0
static void interpret_ui_track_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	RACE_SETUP *race_setup_ptr;
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_TRACK *track_data;
	int data_item_index;

	race_setup_ptr = get_gameflow_next_race_setup();
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_TRACK_SELECT:
				list_element = (LINKED_LIST_ELEMENT *)get_ui_data_item_int(ui_data_item);
				set_gameflow_current_track_element(list_element);
				track_data = (DATABASE_TRACK *)(list_element + 1);
				set_race_setup_track_name(race_setup_ptr, track_data->name);
				break;

			default:
#line 845 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_track_select_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49cf60
static void interpret_ui_collection_mode_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_GAMEPLAY *gameplay_data;
	RACE_SETUP *race_setup_ptr;
	int game_type;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_COLLECTION_MODE:
			case UI_OPTION_MULTIPLAYER_MODE:
				list_element = (LINKED_LIST_ELEMENT *)get_ui_data_item_int(ui_data_item);
				set_gameflow_current_mode_element(list_element);
				gameplay_data = (DATABASE_GAMEPLAY *)(list_element + 1);
				for (game_type = 0; game_type < NUM_GAME_TYPES; game_type++)
				{
					if (!strcmp(game_type_names[game_type], gameplay_data->name))
						break;
				}
				race_setup_ptr = get_gameflow_next_race_setup();
				reset_race_setup(race_setup_ptr);
				set_race_setup_gameplay_type(race_setup_ptr, game_type);
				break;

			default:
#line 942 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_collection_mode_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d020
static void interpret_ui_challenge_series_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	char script_filename[32];
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_CAR *car_data;
	RACE_SETUP *race_setup_ptr;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_CHALLENGE_THEME:
				set_gameflow_current_theme_index(get_ui_data_item_int(ui_data_item));
				break;

			case UI_OPTION_CHALLENGE_SERIES:
				list_element = (LINKED_LIST_ELEMENT *)get_ui_data_item_int(ui_data_item);
				car_data = (DATABASE_CAR *)(list_element + 1);
				set_gameflow_current_car_element(list_element, 0);
				reset_gameflow_race_setups();
				race_setup_ptr = get_gameflow_next_race_setup();
				safe_sprintf(script_filename, sizeof(script_filename), "gameplay\\%s", car_data->challenge_filename);
				load_race_setup_script(race_setup_ptr, script_filename, 0);
				break;

			default:
#line 1029 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_challenge_series_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d0e0
static void interpret_ui_competition_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int setup_valid;
	int more_stages;
	int current_comp_id;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_COMPETITION:
				data_value = get_ui_data_item_int(ui_data_item);
				setup_valid = get_competition_setup_valid();
				current_comp_id = -1;
				more_stages = 0;
				set_gameflow_current_competition_id(data_value);
				if (setup_valid)
				{
					more_stages = competition_has_more_stages();
					current_comp_id = get_competition_current_comp_id();
				}
				if (!more_stages || current_comp_id != data_value)
					set_up_competition();
				set_up_competition_race();
				break;

			default:
#line 1102 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_competition_select_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d190
static void interpret_ui_end_of_round_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_ROUND_END_VIEW_REPLAY:
				update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_REPLAY, 0, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_ROUND_END_EXIT:
				exit_race_to_frontend();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_SELECT, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_ROUND_END_CONTINUE:
				pause_all_sound_groups();
				if (!competition_has_more_stages())
				{
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_END_OF_COMPETITION_SEQUENCE, MODULE_MOVE_TYPE_FORWARDS);
					break;
				}
				update_gameflow_current_stage(GAMEFLOW_STAGE_NEXT_ROUND, 0, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_ROUND_END_SAVE:
				set_gameflow_save_required(1);
				break;

			case UI_OPTION_ROUND_END_RESTART_COMPETITION:
				set_gameflow_auto_save_required(1);
				exit_race_to_frontend();
				set_up_competition();
				set_up_competition_race();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_SELECT, MODULE_MOVE_TYPE_FORWARDS);
				break;

			default:
#line 1193 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unhandled end_of_round option %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d2c0
static void interpret_ui_start_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	set_gameflow_gameflow_type(GAMEFLOW_TYPE_FORD_RACING);
}

// FUNCTION: 0x49d2d0
static void interpret_ui_language_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int language;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_LANGUAGE:
				language = get_ui_data_item_int(ui_data_item);
				deinitialise_application_speech();
				deinitialise_language_database();
				initialise_language_database(language);
				initialise_application_speech();
				reset_gameloop();
				break;

			default:
#line 1268 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_language_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d350
static void interpret_ui_file_screen_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
}

// FUNCTION: 0x49d370
static void interpret_ui_ford_racing_screen_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int ford_racing_type;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_FORD_RACING_TYPE:
				ford_racing_type = get_ui_data_item_int(ui_data_item);
				set_gameflow_ford_racing_type(ford_racing_type);
				switch (ford_racing_type)
				{
					case 1:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COMPETITION_SELECT, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 2:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_CHALLENGE_SELECT, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 3:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_COLLECTION_MODE, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 4:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_DETAILS, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 5:
						start_save();
						break;
				
					default:
#line 1361 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("interpret_ui_ford_racing_screen_data: Illegal ui_option_type %d", ford_racing_type);
						break;
				}
				break;

			default:
#line 1370 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_ford_racing_screen_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d480
static void interpret_ui_game_flow_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int gameflow_type;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_GAMEFLOW:
				gameflow_type = get_ui_data_item_int(ui_data_item);
				set_gameflow_gameflow_type(gameflow_type);
				switch (gameflow_type)
				{
					case 1:
						update_gameflow_current_stage(GAMEFLOW_STAGE_QUICKRACE, 0, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case GAMEFLOW_TYPE_FORD_RACING:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_SINGLEPLAYER_MODE, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case GAMEFLOW_TYPE_MULTIPLAYER:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW_MULTIPLAYER, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case GAMEFLOW_TYPE_OPTIONS:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 5:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_SELECT, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case GAMEFLOW_TYPE_NETWORK:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_MENU, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					default:
#line 1504 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("gameflow_manager: Illegal gameflow type %d!", gameflow->gameflow_type);
						break;
				}
				break;

			default:
#line 1512 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_game_flow_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d5a0
static void interpret_ui_game_flow_multiplayer_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int gameflow_type;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_GAMEFLOW:
				gameflow_type = get_ui_data_item_int(ui_data_item);
				set_gameflow_gameflow_type(gameflow_type);
				switch (gameflow_type)
				{
					case GAMEFLOW_TYPE_NETWORK:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_MENU, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case GAMEFLOW_TYPE_MULTIPLAYER:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_MULTIPLAYER_MODE, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					default:
#line 1590 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("gameflow_manager: Illegal gameflow type %d!", gameflow->gameflow_type);
						break;
				}
				break;

			default:
#line 1598 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_game_flow_multiplayer_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d660
static void interpret_ui_instructions_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_GAME_OPTION_DIFFICULTY_LEVEL:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_skill_level())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_skill_level(data_value);
				}
				break;

			default:
#line 1662 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_instructions_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d6e0
static void interpret_ui_race_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	RACE_SETUP *race_setup_ptr;
	int opponent_car_type;
	int number_of_opponents;
	int data_item_index;

	number_of_opponents = 0;
	opponent_car_type = 1;
	race_setup_ptr = get_gameflow_next_race_setup();
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_GAME_OPTION_DIFFICULTY_LEVEL:
				set_driver_profile_skill_level(get_ui_data_item_int(ui_data_item));
				break;

			case UI_OPTION_RACE_OPTION_NUMBER_OF_LAPS:
				set_race_setup_number_of_laps(race_setup_ptr, get_ui_data_item_int(ui_data_item));
				break;

			case UI_OPTION_RACE_OPTION_NUMBER_OF_OPPONENTS:
				number_of_opponents = get_ui_data_item_int(ui_data_item);
				get_max_ai_drivers_for_race();
				break;

			case UI_OPTION_RACE_OPTION_OPPONENT_CAR_TYPE:
				opponent_car_type = get_ui_data_item_int(ui_data_item);
				break;

			default:
#line 1755 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_race_options_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
	add_race_setup_opponents(race_setup_ptr, number_of_opponents, opponent_car_type);
}

// FUNCTION: 0x49d7d0
static void interpret_ui_race_end_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_RACE_END:
				data_value = get_ui_data_item_int(ui_data_item);
				switch (data_value)
				{
					case RACE_END_OPTION_TYPE_VIEW_REPLAY:
						update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_REPLAY, 0, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case RACE_END_OPTION_TYPE_RETRY:
						gameflow_restart_race();
						break;
				
					case RACE_END_OPTION_TYPE_SELECT_NEW:
					case RACE_END_OPTION_TYPE_EXIT:
						exit_race_to_frontend();
						update_gameflow_current_stage(GAMEFLOW_STAGE_RACE_EXIT, 0, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					default:
#line 1847 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("interpret_ui_options_data: illegal gameflow_race_end_option_type %d", data_value);
						break;
				}
				break;

			default:
#line 1859 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_race_end_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d890
static void interpret_ui_race_results_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
}

// FUNCTION: 0x49d8a0
static void interpret_ui_high_score_name_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	wchar_t name[NAME_LENGTH];
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_DRIVER_PROFILE_NAME:
				char_to_wchar(name, (unsigned char *)get_ui_data_item_string(ui_data_item));
				set_driver_profile_high_score_name(name);
				break;

			default:
#line 1916 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_high_score_name_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d920
static void interpret_ui_rewards_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_UNLOCKING_CHOICE:
				set_goal_selection(get_ui_data_item_int(ui_data_item));
				break;

			default:
#line 1959 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_rewards_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49d990
static void interpret_ui_pause_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_PAUSE_OPTIONS:
				data_value = get_ui_data_item_int(ui_data_item);
				switch (data_value)
				{
					case PAUSE_OPTION_TYPE_RESUME:
						gameflow_unpause_race_for_exit();
						break;
				
					case PAUSE_OPTION_TYPE_RESTART:
						call_gameplay_end_race_function();
						gameflow_restart_race();
						break;
				
					case PAUSE_OPTION_TYPE_RULES:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_PAUSE_INSTRUCTIONS, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case PAUSE_OPTION_TYPE_OPTIONS:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS, MODULE_MOVE_TYPE_FORWARDS);
						set_gameflow_gameflow_type(GAMEFLOW_TYPE_OPTIONS);
						break;
				
					case PAUSE_OPTION_TYPE_RETIRE:
						gameflow_unpause_race();
						notify_entity(5, get_gameplay_entity(), get_gameplay_entity());
						break;
				
					default:
#line 2034 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("interpret_ui_options_data: illegal gameflow_pause_option_type %d", data_value);
						break;
				}
				break;

			default:
#line 2044 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_game_mode_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49daa0
static void interpret_ui_driver_details_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_DRIVER_DETAILS:
				data_value = get_ui_data_item_int(ui_data_item);
				switch (data_value)
				{
					case 1:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_STATS, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 4:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVERP_HIGH_SCORES, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 5:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_TROPHY_COLLECTION, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 2:
					case 3:
						break;
				
					default:
#line 2112 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("interpret_ui_driver_details_data: illegal option_type %d", data_value);
						break;
				}
				break;

			default:
#line 2122 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_driver_details_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49db70
static void interpret_ui_driver_profile_name_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	wchar_t name[NAME_LENGTH];
	char *string;
	int profile_index;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_DRIVER_PROFILE_NAME:
				string = get_ui_data_item_string(ui_data_item);
				profile_index = get_current_driver_profile_index();
				set_driver_profile_to_default_values(profile_index);
				char_to_wchar(name, (unsigned char *)string);
				set_driver_profile_name(profile_index, name);
				break;

			default:
#line 2183 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_driver_profile_name_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49dbf0
static void interpret_ui_driver_select_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int profile_index;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_DRIVER_PROFILE_SELECT:
				profile_index = get_ui_data_item_int(ui_data_item);
				if (profile_index >= NUM_DRIVER_PROFILES)
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_FILE_LOAD, MODULE_MOVE_TYPE_FORWARDS);
				else if (profile_index < 0)
					start_save();
				else
				{
					set_current_driver_profile_index(profile_index);
					set_track_database_highscores(profile_index);
					set_application_volumes();
					if (get_driver_profile_used_flag(profile_index))
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_GAME_FLOW, MODULE_MOVE_TYPE_FORWARDS);
					else
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_DRIVER_NAME_ENTRY, MODULE_MOVE_TYPE_FORWARDS);
					start_frontend_music();
				}
				break;

			default:
#line 2281 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_driver_select_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49dce0
static void interpret_ui_options_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_OPTIONS:
				data_value = get_ui_data_item_int(ui_data_item);
				switch (data_value)
				{
					case 1:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_AUDIO, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 3:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_PLAYER, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 4:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CREDITS, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 5:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_DISPLAY, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					case 6:
						update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_GAME, MODULE_MOVE_TYPE_FORWARDS);
						break;
				
					default:
#line 2353 "\fr3\source\game\gf_intrp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("interpret_ui_options_data: illegal gameflow_option_type %d", data_value);
						break;
				}
				break;

			default:
#line 2363 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_game_mode_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49ddf0
static void interpret_ui_options_audio_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	float volume;
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_SOUND_VOLUME_1:
				volume = get_ui_data_item_float(ui_data_item);
				if ((float)fabs(volume - get_driver_profile_volume(1)) > 0.001f)
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_volume(1, volume);
				}
				break;

			case UI_OPTION_SOUND_VOICES_VOLUME:
				volume = get_ui_data_item_float(ui_data_item);
				if ((float)fabs(volume - get_driver_profile_volume(VOLUME_OPTION_SPEECH)) > 0.001f)
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_volume(VOLUME_OPTION_SPEECH, volume);
				}
				break;

			case UI_OPTION_SOUND_FX_VOLUME:
				volume = get_ui_data_item_float(ui_data_item);
				if ((float)fabs(volume - get_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS)) > 0.001f)
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_volume(VOLUME_OPTION_SOUND_EFFECTS, volume);
				}
				break;

			case UI_OPTION_SOUND_MENU_MUSIC_VOLUME:
				volume = get_ui_data_item_float(ui_data_item);
				if ((float)fabs(volume - get_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND)) > 0.001f)
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_volume(VOLUME_OPTION_MUSIC_FRONTEND, volume);
				}
				break;

			case UI_OPTION_SOUND_OUTPUT_TYPE:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_sound_output_type())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_sound_output_type(data_value);
				}
				break;

			case UI_OPTION_SOUND_SOUNDTRACK:
				if (get_ui_data_item_int(ui_data_item))
					set_gameflow_auto_save_required(1);
				break;

			case UI_OPTION_SOUND_MUSIC_GROUP:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_music_group_type())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_music_group_type(data_value);
					if (get_player_race_running())
					{
						start_ingame_music();
						pause_music_track();
					}
				}
				break;

			case UI_OPTION_SOUND_INGAME_MUSIC_VOLUME:
				volume = get_ui_data_item_float(ui_data_item);
				if ((float)fabs(volume - get_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME)) > 0.001f)
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_volume(VOLUME_OPTION_MUSIC_INGAME, volume);
				}
				break;

			default:
#line 2673 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_audio_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49e050
static void interpret_ui_options_display_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int next_module;
	int data_value;
	int race_state;
	int data_item_index;

	next_module = UI_MODULE_OPTIONS;
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_POSITION_SCREEN:
				next_module = UI_MODULE_POSITION_SCREEN;
				break;

			case UI_OPTION_SCREEN_MODE:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_screen_mode())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_screen_mode(data_value);
				}
				break;

			case UI_OPTION_SPEED_UNITS:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_speed_units())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_speed_units(data_value);
				}
				race_state = get_gameflow_race_state();
				if (race_state == RACE_STATE_TYPE_RUNNING || race_state == RACE_STATE_TYPE_WAITING_TO_START)
					set_hud_speed_units(data_value);
				break;

			case UI_OPTION_TRACK_MAP:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_track_map_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_track_map_enabled(data_value);
				}
				break;

			case UI_OPTION_MIRROR_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_mirror_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_mirror_enabled(data_value);
				}
				race_state = get_gameflow_race_state();
				if (race_state == RACE_STATE_TYPE_RUNNING || race_state == RACE_STATE_TYPE_WAITING_TO_START)
					set_hud_rear_view_mirror_state(data_value);
				break;

			case UI_OPTION_DEFAULT_CAMERA:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_default_camera(0))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_default_camera(0, data_value);
				}
				break;

			default:
#line 2892 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_display_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
	update_gameflow_current_stage(GAMEFLOW_STAGE_UI, next_module, MODULE_MOVE_TYPE_FORWARDS);
}

// FUNCTION: 0x49e220
static void interpret_ui_options_game_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_GAME_OPTION_DIFFICULTY_LEVEL:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_skill_level())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_skill_level(data_value);
				}
				break;

			case UI_OPTION_GAME_OPTION_AUTOSAVE:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_autosave_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_autosave_enabled(data_value);
				}
				break;

			case UI_OPTION_GAME_OPTION_DRIVING_MODEL:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_driving_model())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_driving_model(data_value);
				}
				break;

			case UI_OPTION_GAME_OPTION_MODEL_AUTOMATIC_GEARBOX_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_automatic_gearbox_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_automatic_gearbox_enabled(data_value);
				}
				break;

			case UI_OPTION_GAME_OPTION_MODEL_TRACTION_CONTROL_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_traction_control_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_traction_control_enabled(data_value);
				}
				break;

			case UI_OPTION_GAME_OPTION_MODEL_ANTI_LOCK_BRAKES_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_anti_lock_brakes_enabled())
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_anti_lock_brakes_enabled(data_value);
				}
				break;

			default:
#line 3037 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_game_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49e3b0
static void interpret_ui_options_controls_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int show_settings;
	int show_button_config;
	int show_calibration;
	int player_index;
	int data_value;
	int mapping_type;
	GUID *guid;
	GUID *joystick_guid;
	int data_item_index;
	GUID no_joystick;

	player_index = get_gameflow_controller_options_player_index();
	show_settings = 0;
	show_calibration = 0;
	show_button_config = 0;
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_CONTROLLER_DEVICE:
				data_value = get_ui_data_item_int(ui_data_item);
				guid = get_driver_profile_device_guid(player_index);
				if (data_value >= 0 && data_value < get_joystick_list_count())
				{
					joystick_guid = get_joystick_list_guid(data_value);
					if (memcmp(joystick_guid, guid, sizeof(GUID)))
					{
						set_driver_profile_device_guid(player_index, joystick_guid);
						set_gameflow_auto_save_required(1);
					}
					assign_joystick(player_index, joystick_guid);
					set_driver_profile_controller_type(player_index, CONTROLLER_TYPE_JOYSTICK);
				}
				else
				{
					memset(&no_joystick, 0, sizeof(GUID));
					if (memcmp(&no_joystick, guid, sizeof(GUID)))
					{
						set_driver_profile_device_guid(player_index, &no_joystick);
						set_gameflow_auto_save_required(1);
					}
					assign_joystick(player_index, 0);
					set_driver_profile_controller_type(player_index, CONTROLLER_TYPE_KEYBOARD);
				}
				if (get_user_defined_mapping_index(player_index) == -1)
				{
					if (get_driver_profile_controller_type(player_index) == CONTROLLER_TYPE_KEYBOARD)
					{
						if (player_index == 0)
							mapping_type = 1;
						else
							mapping_type = 2;
					}
					else
						mapping_type = 4;
				}
				else
					mapping_type = 6;
				set_driver_profile_controller_mapping_type(player_index, mapping_type);
				break;

			case UI_OPTION_CONTROLLER_TYPE:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_controller_type(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_controller_type(player_index, data_value);
					if (get_user_defined_mapping_index(player_index) == -1)
					{
						if (data_value == CONTROLLER_TYPE_KEYBOARD)
						{
							if (player_index == 0)
								mapping_type = 1;
							else
								mapping_type = 2;
						}
						else
							mapping_type = 4;
					}
					else
						mapping_type = 6;
					set_driver_profile_controller_mapping_type(player_index, mapping_type);
				}
				break;

			case UI_OPTION_CONTROLLER_MAPPING:
				show_button_config = 1;
				break;

			case UI_OPTION_CONTROLLER_STEERING_WHEEL_SETTINGS:
#line 3395 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				debug_printf("show settings (wheel)");
				show_settings = 1;
				break;

			case UI_OPTION_CONTROLLER_VIBRATION:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_controller_vibration(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_controller_vibration(player_index, data_value);
				}
				break;

			case UI_OPTION_CONTROLLER_MODEL_PRESSURE_SENSITIVE_BUTTON_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_pressure_sensitive_button_enabled(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_pressure_sensitive_button_enabled(player_index, data_value);
				}
				break;

			default:
#line 3437 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_controls_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
	if (show_button_config)
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG, MODULE_MOVE_TYPE_FORWARDS);
	else if (show_settings)
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL, MODULE_MOVE_TYPE_FORWARDS);
	else if (show_calibration)
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_CALIBRATION, MODULE_MOVE_TYPE_FORWARDS);
	else
	{
		get_driver_profile_device_guid(player_index);
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_PLAYER, MODULE_MOVE_TYPE_FORWARDS);
	}
}

// FUNCTION: 0x49e6f0
static void interpret_ui_options_controls_player_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_CONTROLLER_OPTIONS_PLAYER_INDEX:
				set_gameflow_controller_options_player_index(get_ui_data_item_int(ui_data_item));
				break;

			default:
#line 3524 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_controls_player_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49e780
static void interpret_ui_options_steering_wheel_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	float float_value;
	int player_index;
	int show_calibration_screen;
	int data_item_index;

	show_calibration_screen = 0;
	player_index = get_gameflow_controller_options_player_index();
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_CONTROLLER_CALIBRATE:
				show_calibration_screen = 1;
				break;

			case UI_OPTION_CONTROLLER_VIBRATION:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_controller_vibration(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_controller_vibration(player_index, data_value);
				}
				break;

			case UI_OPTION_CONTROLLER_MODEL_PRESSURE_SENSITIVE_BUTTON_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_pressure_sensitive_button_enabled(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_pressure_sensitive_button_enabled(player_index, data_value);
				}
				break;

			case UI_OPTION_CONTROLLER_COMBINE_PEDAL_AXIS:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_combine_pedal_axis(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_combine_pedal_axis(player_index, data_value);
				}
				break;

			case UI_OPTION_CONTROLLER_DEADZONE:
				float_value = get_ui_data_item_float(ui_data_item);
				switch (get_driver_profile_controller_type(player_index))
				{
					case CONTROLLER_TYPE_STEERING_WHEEL:
						if (float_value != get_driver_profile_steering_wheel_deadzone(player_index))
						{
							set_gameflow_auto_save_required(1);
							set_driver_profile_steering_wheel_deadzone(player_index, float_value);
						}
						break;
				
					case CONTROLLER_TYPE_JOYSTICK:
					default:
						if (float_value != get_driver_profile_joystick_deadzone(player_index))
						{
							set_gameflow_auto_save_required(1);
							set_driver_profile_joystick_deadzone(player_index, float_value);
						}
						break;
				}
				break;

			case UI_OPTION_CONTROLLER_FORCE_FEEDBACK_ENABLED:
				data_value = get_ui_data_item_int(ui_data_item);
				if (data_value != get_driver_profile_force_feedback_enabled(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_force_feedback_enabled(player_index, data_value);
				}
				break;

			case UI_OPTION_CONTROLLER_FORCE_FEEDBACK_STRENGTH:
				float_value = get_ui_data_item_float(ui_data_item);
				if (float_value != get_driver_profile_force_feedback_strength(player_index))
				{
					set_gameflow_auto_save_required(1);
					set_driver_profile_force_feedback_strength(player_index, float_value);
				}
				break;

			case UI_OPTION_CONTROLLER_LINEARITY:
				float_value = get_ui_data_item_float(ui_data_item);
				switch (get_driver_profile_controller_type(player_index))
				{
					case CONTROLLER_TYPE_STEERING_WHEEL:
						if (float_value != get_driver_profile_steering_wheel_linearity(player_index))
						{
							set_gameflow_auto_save_required(1);
							set_driver_profile_steering_wheel_linearity(player_index, float_value);
						}
						break;
				
					case CONTROLLER_TYPE_JOYSTICK:
					default:
						if (float_value != get_driver_profile_joystick_linearity(player_index))
						{
							set_gameflow_auto_save_required(1);
							set_driver_profile_joystick_linearity(player_index, float_value);
						}
						break;
				}
				break;

			default:
#line 3738 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_options_steering_wheel_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
	if (show_calibration_screen)
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_CALIBRATION, MODULE_MOVE_TYPE_FORWARDS);
	else
		update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_OPTIONS_CONTROLS_TYPE, MODULE_MOVE_TYPE_FORWARDS);
}

// FUNCTION: 0x49ea20
static void interpret_ui_net_menu_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	NETWORK_SESSION_SEARCH *search;
	int data_item_index;

	reset_race_setup(get_gameflow_next_race_setup());
	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_NET_MENU_CREATE:
				if (get_ui_data_item_int(ui_data_item))
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_CREATE, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_NET_MENU_ENTER_SERVER:
				if (get_ui_data_item_int(ui_data_item))
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_ENTER_GAME_SERVER, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_NET_MENU_SEARCH:
				if (get_ui_data_item_int(ui_data_item))
				{
					search = get_network_race_search();
					if (search)
					{
						reset_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME), search);
						destroy_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME), search);
					}
					set_network_race_search(create_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME)));
					update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_OPTI_SEARCH_SETTINGS, MODULE_MOVE_TYPE_FORWARDS);
				}
				break;

			default:
#line 3965 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_network_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49eb40
static void interpret_ui_net_quick_match_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	NETWORK_SESSION_SEARCH *search;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		if (ui_data_item->option_enum == UI_OPTION_NET_QUICK_MATCH)
		{
			if (!get_ui_data_item_int(ui_data_item))
			{
				search = get_network_race_search();
				if (search)
				{
					reset_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME), search);
					destroy_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME), search);
				}
				set_network_race_search(create_network_session_search(get_game_memory_pool(MEMORY_POOL_GAME)));
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_QUICK_SEARCH, MODULE_MOVE_TYPE_FORWARDS);
			}
			else
			{
				set_network_race_session(get_network_session_search_first_session(get_network_race_search()));
				join_network_race_session(0);
				start_network_race();
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_CONNECTING_TO_SERVER, MODULE_MOVE_TYPE_FORWARDS);
			}
		}
	}
}

// FUNCTION: 0x49ec10
static void interpret_ui_net_settings_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int data_value;
	NETWORK_RACE_MACHINE *machine;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_NET_SETTINGS_CHANGED:
				if (get_network_connection_type() == NETWORK_ROLE_SERVER)
				{
					update_network_race_settings();
					data_value = get_ui_data_item_int(ui_data_item);
					if (ui_data_output_ptr->ui_module_id == UI_MODULE_NET_ALTER_SETTINGS && data_value)
					{
						send_invalidate_network_race_participants();
						machine = get_local_network_race_machine();
						if (machine)
							set_network_race_machine_car(machine->car_id, machine->livery, machine);
					}
				}
				break;

			default:
#line 4124 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unhandled ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}

// FUNCTION: 0x49ecb0
static void interpret_ui_net_lobby_data(UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr)
{
	int role;
	int data_item_index;

	for (data_item_index = 0; data_item_index < ui_data_output_ptr->num_data_items; data_item_index++)
	{
		UI_DATA_STRUCT *ui_data_item = &ui_data_output_ptr->ui_data_array[data_item_index];

		switch (ui_data_item->option_enum)
		{
			case UI_OPTION_NET_LOBBY_ALTER_SETTINGS:
				set_local_network_race_machine_state(4);
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_ALTER_SETTINGS, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_NET_LOBBY_CAR_SELECT:
				set_local_network_race_machine_state(1);
				update_gameflow_current_stage(GAMEFLOW_STAGE_UI, UI_MODULE_NET_CAR_SELECT, MODULE_MOVE_TYPE_FORWARDS);
				break;

			case UI_OPTION_NET_LOBBY_READY:
				if (get_local_network_race_machine()->car_id != -1)
				{
					role = get_network_connection_type();
					if (role == NETWORK_ROLE_SERVER)
					{
						set_race_setup_gameplay_type(get_gameflow_next_race_setup(), 1);
						set_local_network_race_machine_state(3);
					}
					else if (role == NETWORK_ROLE_CLIENT)
						set_local_network_race_machine_state(3);
				}
				break;

			default:
#line 4225 "\fr3\source\game\gf_intrp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("interpret_ui_network_data: Illegal ui_option_type %d", ui_data_item->option_enum);
				break;
		}
	}
}
