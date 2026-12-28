/* \fr3\source\ui\ui_inter.c: starting and stopping UI modules (screens). Names are FR2's; UI module types are numbers
   until their enum is known (FR3 has 75, FR2's UI_MODULE_TYPE fewer). */

#include <debug.h>
#include <ev_push.h>
#include <ui_object.h>
#include <ui_scrns.h>
#include <ui_inter.h>
#include <ui_init.h>

extern void start_loading_screen(float a, int b);
extern void stop_loading_screen(void);

char *ui_module_state_names[] =
{
	"UI_MODULE_STATE_INVALID",
	"UI_MODULE_STATE_BACK",
	"UI_MODULE_STATE_DONE",
	"UI_MODULE_STATE_READY",
	"UI_MODULE_STATE_RUNNING"
};

int game_flow_ui_module_state = UI_MODULE_STATE_READY;
int ui_module_running = 0;
UI_DATA_OUTPUT_STRUCT *ui_data_output_ptr;

// FUNCTION: 0x4a5c70
UI_DATA_OUTPUT_STRUCT *get_ui_data_output_ptr(void)
{
	return ui_data_output_ptr;
}

// FUNCTION: 0x4a5db0
UI_OBJECT *get_ui_module_object_ptr(int type)
{
	switch (type)
	{
		case eUI_MODULE_INVALID:
		case UI_MODULE_POSITION_SCREEN:
		case UI_MODULE_VIEW_CAR:
		default:
#line 547 "\fr3\source\ui\ui_inter.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown UI_MODULE type %d", type);
			return NULL;
		case UI_MODULE_CAR_SELECT:
		case UI_MODULE_COMPETITION_CAR_SELECT:
		case UI_MODULE_NET_CAR_SELECT:
			return get_ui_car_screen();
		case UI_MODULE_CHALLENGE_SELECT:
			return get_ui_challenge_screen();
		case UI_MODULE_COLLECTION_MODE:
		case UI_MODULE_MULTIPLAYER_MODE:
			return get_ui_cmode_screen();
		case UI_MODULE_COLLECTION_STATUS:
			return get_ui_state_screen();
		case UI_MODULE_COMPETITION_DESCRIPTION:
			return get_ui_competition_details_screen();
		case UI_MODULE_COMPETITION_SELECT:
			return get_ui_competition_select_screen();
		case UI_MODULE_DRIVER_DETAILS:
			return get_ui_driver_details_screen();
		case UI_MODULE_DRIVER_STATS:
			return get_ui_stats_screen();
		case UI_MODULE_DRIVER_NAME_ENTRY:
		case UI_MODULE_HIGH_SCORE_NAME_ENTRY:
			return get_ui_keyboard_screen();
		case UI_MODULE_DRIVER_RATING:
			return get_ui_drrat_screen();
		case UI_MODULE_DRIVER_RECORDS:
		case UI_MODULE_HIGH_SCORE_TABLE:
			return get_ui_high_score_screen();
		case UI_MODULE_DRIVER_SELECT:
			return get_ui_drsel_screen();
		case UI_MODULE_DRIVER_SETTINGS:
		case UI_MODULE_OPTIONS_GAME:
			return get_ui_game_options_screen();
		case UI_MODULE_FILE_AUTOSAVE:
		case UI_MODULE_FILE_LOAD:
		case UI_MODULE_FILE_LOAD_AT_BOOTUP:
		case UI_MODULE_FILE_SAVE:
			return get_ui_file_screen();
		case UI_MODULE_SINGLEPLAYER_MODE:
			return get_ui_ford_screen();
		case UI_MODULE_GAME_FLOW:
			return get_ui_gamef_screen();
		case UI_MODULE_GAME_FLOW_MULTIPLAYER:
			return get_ui_multi_screen();
		case UI_MODULE_INSTRUCTIONS:
		case UI_MODULE_PAUSE_INSTRUCTIONS:
			return get_ui_instructions_screen();
		case UI_MODULE_LANGUAGE:
			return get_ui_language_screen();
		case UI_MODULE_LOADING_ATTRACT_MODE:
		case UI_MODULE_LOADING_RACE:
			return get_ui_loading_screen();
		case UI_MODULE_NET_ALTER_SETTINGS:
		case UI_MODULE_NET_CREATE:
			return get_ui_net_create_screen();
		case UI_MODULE_NET_GAMES:
			return get_ui_net_games_screen();
		case UI_MODULE_NET_LOBBY:
			return get_ui_net_lobby_screen();
		case UI_MODULE_NET_MENU:
			return get_ui_net_menu_screen();
		case UI_MODULE_NET_QUICK_MATCH:
			return get_ui_quick_match_screen();
		case UI_MODULE_NET_SEARCH:
		case UI_MODULE_NET_QUICK_SEARCH:
		case UI_MODULE_NET_OPTI_SEARCH:
		case UI_MODULE_NET_CONNECTING_TO_SERVER:
			return get_ui_net_search_screen();
		case UI_MODULE_NET_POSITIONS:
		case UI_MODULE_ROUND_RESULTS:
		case UI_MODULE_COMPETITION_STATUS:
		case UI_MODULE_COMPETITION_RESULTS:
			return get_ui_cmpr_screen();
		case UI_MODULE_NET_OPTI_SEARCH_SETTINGS:
			return get_ui_net_game_settings_screen();
		case UI_MODULE_NET_OPTI_MATCH_LIST:
			return get_ui_net_game_list_screen();
		case UI_MODULE_OPTIONS:
			return get_ui_options_screen();
		case UI_MODULE_OPTIONS_AUDIO:
			return get_ui_audio_options_screen();
		case UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG:
			return get_ui_pc_controls_screen();
		case UI_MODULE_OPTIONS_CONTROLS_CALIBRATION:
			return get_ui_calibration_screen();
		case UI_MODULE_OPTIONS_CONTROLS_PLAYER:
			return get_ui_player_screen();
		case UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL:
			return get_ui_wheel_screen();
		case UI_MODULE_OPTIONS_CONTROLS_TYPE:
			return get_ui_controls_screen();
		case UI_MODULE_OPTIONS_CREDITS:
			return get_ui_credits_screen();
		case UI_MODULE_OPTIONS_DISPLAY:
			return get_ui_display_options_screen();
		case UI_MODULE_PAUSE_OPTIONS_PLAYER_1:
		case UI_MODULE_PAUSE_OPTIONS_PLAYER_2:
			return get_ui_pause_screen();
		case UI_MODULE_RACE_END:
			return get_ui_race_end_screen();
		case UI_MODULE_RACE_OPTIONS:
			return get_ui_race_options_screen();
		case UI_MODULE_RACE_RESULTS:
			return get_ui_race_results_screen();
		case UI_MODULE_REWARDS:
			return get_ui_rewards_screen();
		case UI_MODULE_SCREEN_FREQUENCY:
			return get_ui_freq_screen();
		case UI_MODULE_START:
			return get_ui_start_screen();
		case UI_MODULE_TRACK_SELECT:
			return get_ui_track_select_screen();
		case UI_MODULE_TROPHY_COLLECTION:
			return get_ui_trophy_collection_screen();
		case UI_MODULE_ROUND_INTRO:
			return get_ui_rndin_screen();
		case UI_MODULE_COMPETITION_INTRO:
			return get_ui_cmpin_screen();
		case UI_MODULE_END_OF_ROUND:
			return get_ui_ernd_screen();
		case UI_MODULE_END_OF_COMPETITION_SEQUENCE:
			return get_ui_endc_screen();
		case UI_MODULE_END_OF_ALL_COMPETITIONS:
			return get_ui_endfc_screen();
		case UI_MODULE_DRIVERP_HIGH_SCORES:
			return get_ui_driver_highscores_screen();
		case UI_MODULE_ENTER_GAME_SERVER:
			return get_ui_servr_screen();
	}
}

// FUNCTION: 0x4a5fd0
void start_ui_module(int type, UI_DATA_OUTPUT_STRUCT *current_ui_data_output_ptr)
{
	if (ui_module_running)
		pop_ui_screen(0);
	ui_module_running = 1;
	switch (type)
	{
		case UI_MODULE_LOADING_ATTRACT_MODE:
		case UI_MODULE_LOADING_RACE:
			start_loading_screen(0.0f, 1);
			break;
		default:
			push_stop_events();
			push_events(ui_events, "UI Events");
			break;
	}
	ui_data_output_ptr = current_ui_data_output_ptr;
	if (current_ui_data_output_ptr)
		initialise_ui_data_output(current_ui_data_output_ptr, type);
	set_game_flow_ui_module_state(UI_MODULE_STATE_RUNNING);
	push_ui_screen(get_ui_module_object_ptr(type));
}

// FUNCTION: 0x4a6050
void stop_ui_module(int type)
{
	UI_OBJECT *head = get_ui_screen_stack_head();

	set_game_flow_ui_module_state(UI_MODULE_STATE_READY);
	set_back_event_function_ptr(0);
	if (type != UI_MODULE_LOADING_RACE && type != UI_MODULE_LOADING_ATTRACT_MODE)
		pop_to_stop_events();
	else
		stop_loading_screen();
	if (head)
		reset_ui_object(head);
}

// FUNCTION: 0x4a60a0
void set_game_flow_ui_module_state(int state)
{
	game_flow_ui_module_state = state;
}

// FUNCTION: 0x4a60b0
int get_game_flow_ui_module_state(void)
{
	return game_flow_ui_module_state;
}

// FUNCTION: 0x4a60c0
void reset_ui_object(UI_OBJECT *obj)
{
	UI_OBJECT *child;
	UI_OBJECT *next;

	fn_set_ui_object_state[obj->type](obj, 0);
	child = fn_get_ui_object_child[obj->type](obj);
	if (child)
		reset_ui_object(child);
	next = fn_get_ui_object_next[obj->type](obj);
	if (next)
		reset_ui_object(next);
}
