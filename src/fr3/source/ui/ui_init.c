/* \fr3\source\ui\ui_init.c (the path is TIR's): the UI's selected object, its events and its colours. Most names are FR2's; the
   colours' names and those of the functions FR2 doesn't have are ours. Original range 0x4a5290-0x4a5c63. */

#include <control.h>
#include <ev_push.h>
#include <flag582ab0.h>
#include <frametime.h>
#include <gameflow.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_scrns.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_msgbx.h>

#define MAX_REPEAT_DELAY 0.4f
#define MIN_REPEAT_DELAY 0.166666f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define NUM_UI_PLAYERS 2
#define UI_PLAYER_VALID(x) ((x) >= 0 && (x) < maximum_local_players)

extern void load_ui_graphics(void);
extern void destroy_ui_graphics(void);
extern void create_application_control_objects(int player_enum, int event_set);
extern void disable_events(void);
extern int get_ui_error_screen_drawable(void);
extern int get_gameflow_next_race_setup(void);
extern int get_gameflow_number_of_players(void);
extern int get_gameflow_current_stage(void);
extern int get_gameflow_current_ui_module_type(void);
extern int get_player_race_running(void);
extern int get_gameflow_controller_options_player_index(void);

int ui_allow_back_event_flag = 1;
int ui_back_sound_effect = 2;
int ui_select_sound_effect = 1;
static UI_OBJECT *selected_object = 0;
static int events_player_enum = 0;
static float repeat_delay[4] = {MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY};
static float repeat_timer[4] = {MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY};
/* Timers without FR2 names; nothing calls their two functions. */
static float repeat2_timer[4] = {MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY};
static float repeat3_timer[4] = {MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY, MAX_REPEAT_DELAY};

/* UI_MODULE_TYPES' names; the missing comma after UI_MODULE_ROUND_INTRO is the original's. */
char *ui_module_type_names[] =
{
	"INVALID",
	"UI_MODULE_CAR_SELECT",
	"UI_MODULE_CHALLENGE_SELECT",
	"UI_MODULE_COLLECTION_MODE",
	"UI_MODULE_COLLECTION_STATUS",
	"UI_MODULE_COMPETITION_CAR_SELECT",
	"UI_MODULE_COMPETITION_DESCRIPTION",
	"UI_MODULE_COMPETITION_SELECT",
	"UI_MODULE_DRIVER_DETAILS",
	"UI_MODULE_DRIVER_NAME_ENTRY",
	"UI_MODULE_DRIVER_RATING",
	"UI_MODULE_DRIVER_RECORDS",
	"UI_MODULE_DRIVER_SELECT",
	"UI_MODULE_DRIVER_SETTINGS",
	"UI_MODULE_DRIVER_STATS",
	"UI_MODULE_FILE_AUTOSAVE",
	"UI_MODULE_FILE_LOAD",
	"UI_MODULE_FILE_LOAD_AT_BOOTUP",
	"UI_MODULE_FILE_SAVE",
	"UI_MODULE_GAME_FLOW",
	"UI_MODULE_GAME_FLOW_MULTIPLAYER",
	"UI_MODULE_HIGH_SCORE_NAME_ENTRY",
	"UI_MODULE_HIGH_SCORE_TABLE",
	"UI_MODULE_INSTRUCTIONS",
	"UI_MODULE_LANGUAGE",
	"UI_MODULE_LOADING_ATTRACT_MODE",
	"UI_MODULE_LOADING_RACE",
	"UI_MODULE_MULTIPLAYER_MODE",
	"UI_MODULE_NET_ALTER_SETTINGS",
	"UI_MODULE_NET_CAR_SELECT",
	"UI_MODULE_NET_CREATE",
	"UI_MODULE_NET_GAMES",
	"UI_MODULE_NET_LOBBY",
	"UI_MODULE_NET_MENU",
	"UI_MODULE_NET_QUICK_MATCH",
	"UI_MODULE_NET_SEARCH",
	"UI_MODULE_NET_POSITIONS",
	"UI_MODULE_NET_QUICK_SEARCH",
	"UI_MODULE_NET_OPTI_SEARCH_SETTINGS",
	"UI_MODULE_NET_OPTI_SEARCH",
	"UI_MODULE_NET_OPTI_MATCH_LIST",
	"UI_MODULE_NET_CONNECTING_TO_SERVER",
	"UI_MODULE_OPTIONS",
	"UI_MODULE_OPTIONS_AUDIO",
	"UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG",
	"UI_MODULE_OPTIONS_CONTROLS_CALIBRATION",
	"UI_MODULE_OPTIONS_CONTROLS_PLAYER",
	"UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL",
	"UI_MODULE_OPTIONS_CONTROLS_TYPE",
	"UI_MODULE_OPTIONS_CREDITS",
	"UI_MODULE_OPTIONS_DISPLAY",
	"UI_MODULE_OPTIONS_GAME",
	"UI_MODULE_PAUSE_INSTRUCTIONS",
	"UI_MODULE_PAUSE_OPTIONS_PLAYER_1",
	"UI_MODULE_PAUSE_OPTIONS_PLAYER_2",
	"UI_MODULE_POSITION_SCREEN",
	"UI_MODULE_RACE_END",
	"UI_MODULE_RACE_OPTIONS",
	"UI_MODULE_RACE_RESULTS",
	"UI_MODULE_REWARDS",
	"UI_MODULE_SCREEN_FREQUENCY",
	"UI_MODULE_SINGLEPLAYER_MODE",
	"UI_MODULE_START",
	"UI_MODULE_TRACK_SELECT",
	"UI_MODULE_TROPHY_COLLECTION",
	"UI_MODULE_VIEW_CAR",
	"UI_MODULE_ROUND_INTRO"
	"UI_MODULE_COMPETITION_INTRO",
	"UI_MODULE_ROUND_RESULTS",
	"UI_MODULE_COMPETITION_STATUS",
	"UI_MODULE_COMPETITION_RESULTS",
	"UI_MODULE_END_OF_ROUND",
	"UI_MODULE_END_OF_COMPETITION_SEQUENCE",
	"UI_MODULE_END_OF_ALL_COMPETITIONS",
	"UI_MODULE_DRIVERP_HIGH_SCORES",
	"UI_MODULE_ENTER_GAME_SERVER",
	0
};

RGB_COLOUR ui_dark_grey_colour; /* nothing uses it */
RGB_COLOUR ui_text_colour;
RGB_COLOUR ui_highlighted_text_colour;
RGB_COLOUR ui_highlighted_text_colour_cycle_to;
RGB_COLOUR ui_disabled_colour;
RGB_COLOUR ui_black_colour;
RGB_COLOUR ui_red_text_colour;
RGB_COLOUR ui_grey_button_text_colour;
RGB_COLOUR ui_difficulty_level_colour[4];
static void (*back_event_function_ptr)();

void ui_player_two_events(void);
static void select_up_ui_object(EVENT *ev);
static void select_down_ui_object(EVENT *ev);
static void select_left_ui_object(EVENT *ev);
static void select_right_ui_object(EVENT *ev);
static int ui_update_repeat_timer(EVENT *ev);

// FUNCTION: 0x4a5290
void initialise_application_ui_system(void)
{
	load_ui_graphics();
	ui_disabled_colour.r = 0x32;
	ui_disabled_colour.g = 0x32;
	ui_disabled_colour.b = 0x32;
	ui_disabled_colour.a = 0x66;
	ui_grey_button_text_colour.r = 0x9b;
	ui_grey_button_text_colour.g = 0x9b;
	ui_grey_button_text_colour.b = 0x9b;
	ui_grey_button_text_colour.a = 0xff;
	ui_highlighted_text_colour.r = 0xce;
	ui_highlighted_text_colour.g = 0xce;
	ui_highlighted_text_colour.b = 0xce;
	ui_highlighted_text_colour.a = 0xff;
	ui_text_colour.r = 0x32;
	ui_text_colour.g = 0x32;
	ui_text_colour.b = 0x32;
	ui_text_colour.a = 0xff;
	ui_highlighted_text_colour_cycle_to.r = 0xff;
	ui_highlighted_text_colour_cycle_to.g = 0xff;
	ui_highlighted_text_colour_cycle_to.b = 0x7c;
	ui_highlighted_text_colour_cycle_to.a = 0xff;
	ui_black_colour.r = 0x0;
	ui_black_colour.g = 0x0;
	ui_black_colour.b = 0x0;
	ui_black_colour.a = 0xff;
	ui_red_text_colour.r = 0xce;
	ui_red_text_colour.g = 0x30;
	ui_red_text_colour.b = 0x0;
	ui_red_text_colour.a = 0xff;
	ui_difficulty_level_colour[1].r = 0x7b;
	ui_difficulty_level_colour[1].g = 0xd4;
	ui_difficulty_level_colour[1].b = 0x0;
	ui_difficulty_level_colour[1].a = 0xff;
	ui_difficulty_level_colour[2].r = 0xc8;
	ui_difficulty_level_colour[2].g = 0xaf;
	ui_difficulty_level_colour[2].b = 0x0;
	ui_difficulty_level_colour[2].a = 0xff;
	ui_difficulty_level_colour[3].r = 0xc8;
	ui_difficulty_level_colour[3].g = 0x53;
	ui_difficulty_level_colour[3].b = 0x1e;
	ui_difficulty_level_colour[3].a = 0xff;
	back_event_function_ptr = 0;
}

// FUNCTION: 0x4a53b0
void deinitialise_application_ui_system(void)
{
	destroy_ui_graphics();
}

// FUNCTION: 0x4a53c0
void push_ui_events_for_all_players(void)
{
	push_events(ui_events_for_all_players, "All PLAYERS  Events");
}

// FUNCTION: 0x4a53e0
void ui_events_for_all_players(void)
{
	int i;

	for (i = 0; i < NUM_UI_PLAYERS; i++)
	{
		if (UI_PLAYER_VALID(i))
		{
			set_player_enum_for_next_push_events_only(i);
			ui_events();
		}
	}
}

// FUNCTION: 0x4a5410
void ui_player_two_events(void)
{
	set_player_enum_for_next_push_events_only(1);
	ui_events();
}

// FUNCTION: 0x4a5420
void set_player_enum_for_next_push_events_only(int player_enum)
{
	events_player_enum = player_enum;
}

// FUNCTION: 0x4a5430
void ui_events(void)
{
	create_application_control_objects(events_player_enum, 5);
	events_player_enum = 0;
}

// FUNCTION: 0x4a5450
void ui_select(EVENT *ev)
{
	int ui_arg = ev->event_type;

	if (fn_get_ui_object_function[selected_object->type](selected_object)
		&& fn_call_ui_object_function[selected_object->type](selected_object, ui_arg) && ui_select_sound_effect)
		play_application_2d_sound_effect(ui_select_sound_effect);
	ui_select_sound_effect = 1;
	disable_events();
}

// FUNCTION: 0x4a54b0
void ui_back(EVENT *ev)
{
	if (ui_allow_back_event_flag == 1 && !get_ui_error_screen_drawable() && !is_a_popup_active())
	{
		if (ui_back_sound_effect)
			play_application_2d_sound_effect(ui_back_sound_effect);
		if (back_event_function_ptr)
			back_event_function_ptr(selected_object, 0);
		else
			set_game_flow_ui_module_state(1);
	}
	else
		play_application_2d_sound_effect(9);
	disable_events();
}

// FUNCTION: 0x4a5520
void ui_up(EVENT *ev)
{
	if (ui_update_repeat_timer(ev))
		select_up_ui_object(ev);
}

// FUNCTION: 0x4a5540
static void select_up_ui_object(EVENT *ev)
{
	UI_OBJECT *next_obj = fn_get_ui_object_up_connection[selected_object->type](selected_object);

	while (next_obj && next_obj != selected_object
		&& (!fn_get_ui_object_drawable[next_obj->type](next_obj) || fn_get_ui_object_disabled[next_obj->type](next_obj)))
		next_obj = fn_get_ui_object_up_connection[next_obj->type](next_obj);
	if (next_obj && next_obj != selected_object)
	{
		set_ui_selected_object(next_obj);
		play_application_2d_sound_effect(16);
	}
	else
	{
		int flag = 4;

		fn_call_ui_object_highlighted_function[selected_object->type](selected_object, (int)&flag);
	}
}

// FUNCTION: 0x4a55e0
void ui_down(EVENT *ev)
{
	if (ui_update_repeat_timer(ev))
		select_down_ui_object(ev);
}

// FUNCTION: 0x4a5600
static void select_down_ui_object(EVENT *ev)
{
	UI_OBJECT *next_obj = fn_get_ui_object_down_connection[selected_object->type](selected_object);

	while (next_obj && next_obj != selected_object
		&& (!fn_get_ui_object_drawable[next_obj->type](next_obj) || fn_get_ui_object_disabled[next_obj->type](next_obj)))
		next_obj = fn_get_ui_object_down_connection[next_obj->type](next_obj);
	if (next_obj && next_obj != selected_object)
	{
		set_ui_selected_object(next_obj);
		play_application_2d_sound_effect(16);
	}
	else
	{
		int flag = 1;

		fn_call_ui_object_highlighted_function[selected_object->type](selected_object, (int)&flag);
	}
}

// FUNCTION: 0x4a56a0
void ui_left(EVENT *ev)
{
	if (ui_update_repeat_timer(ev))
		select_left_ui_object(ev);
}

// FUNCTION: 0x4a56c0
static void select_left_ui_object(EVENT *ev)
{
	UI_OBJECT *next_obj = fn_get_ui_object_left_connection[selected_object->type](selected_object);

	while (next_obj && next_obj != selected_object
		&& (!fn_get_ui_object_drawable[next_obj->type](next_obj) || fn_get_ui_object_disabled[next_obj->type](next_obj)))
		next_obj = fn_get_ui_object_left_connection[next_obj->type](next_obj);
	if (next_obj && next_obj != selected_object)
	{
		set_ui_selected_object(next_obj);
		play_application_2d_sound_effect(8);
	}
	else
	{
		int flag = 2;

		fn_call_ui_object_highlighted_function[selected_object->type](selected_object, (int)&flag);
	}
}

// FUNCTION: 0x4a5760
void ui_right(EVENT *ev)
{
	if (ui_update_repeat_timer(ev))
		select_right_ui_object(ev);
}

// FUNCTION: 0x4a5780
static void select_right_ui_object(EVENT *ev)
{
	UI_OBJECT *next_obj = fn_get_ui_object_right_connection[selected_object->type](selected_object);

	while (next_obj && next_obj != selected_object
		&& (!fn_get_ui_object_drawable[next_obj->type](next_obj) || fn_get_ui_object_disabled[next_obj->type](next_obj)))
		next_obj = fn_get_ui_object_right_connection[next_obj->type](next_obj);
	if (next_obj && next_obj != selected_object)
	{
		set_ui_selected_object(next_obj);
		play_application_2d_sound_effect(8);
	}
	else
	{
		int flag = 3;

		fn_call_ui_object_highlighted_function[selected_object->type](selected_object, (int)&flag);
	}
}

// FUNCTION: 0x4a5820
void ui_analogue_left_right_function(EVENT *ev)
{
	static int left_events = 0;
	static int right_events = 0;

	if (ev->input_data < 0.3)
	{
		if (!(left_events & (1 << ev->control_type)))
		{
			left_events |= 1 << ev->control_type;
			select_left_ui_object(ev);
		}
	}
	else
		left_events &= ~(1 << ev->control_type);
	if (ev->input_data > 0.7f)
	{
		if (!(right_events & (1 << ev->control_type)))
		{
			right_events |= 1 << ev->control_type;
			select_right_ui_object(ev);
		}
	}
	else
		right_events &= ~(1 << ev->control_type);
}

// FUNCTION: 0x4a58d0
void ui_analogue_up_down_function(EVENT *ev)
{
	static int down_events = 0;
	static int up_events = 0;

	if (ev->input_data < 0.3)
	{
		if (!(down_events & (1 << ev->control_type)))
		{
			down_events |= 1 << ev->control_type;
			select_down_ui_object(ev);
		}
	}
	else
		down_events &= ~(1 << ev->control_type);
	if (ev->input_data > 0.7f)
	{
		if (!(up_events & (1 << ev->control_type)))
		{
			up_events |= 1 << ev->control_type;
			select_up_ui_object(ev);
		}
	}
	else
		up_events &= ~(1 << ev->control_type);
}

// FUNCTION: 0x4a5980
void set_ui_selected_object(UI_OBJECT *obj)
{
	if (selected_object)
		fn_set_ui_object_highlighted[selected_object->type](selected_object, 0);
	selected_object = obj;
	if (obj)
	{
		fn_set_ui_object_highlighted[obj->type](obj, 1);
		fn_call_ui_object_highlighted_function[selected_object->type](selected_object, 0);
	}
}

// FUNCTION: 0x4a59e0
UI_OBJECT *get_ui_selected_object(void)
{
	return selected_object;
}

// FUNCTION: 0x4a59f0
void set_back_event_function_ptr(void (*function_ptr)())
{
	back_event_function_ptr = function_ptr;
}

// FUNCTION: 0x4a5a00
int ui_update_repeat_timer(EVENT *ev)
{
	int player = ev->player_index;
	int return_flag = 0;

	if (ev->event_type == EVENT_TYPE_PRESSED)
	{
		repeat_delay[player] = MAX_REPEAT_DELAY;
		repeat_timer[player] = MAX_REPEAT_DELAY;
		return_flag = 1;
	}
	else
	{
		repeat_delay[player] -= frame_time * 0.5f;
		repeat_delay[player] = CLAMP(repeat_delay[player], MIN_REPEAT_DELAY, MAX_REPEAT_DELAY);
		repeat_timer[player] -= frame_time;
		if (repeat_timer[player] < 0.0f)
		{
			repeat_timer[player] = repeat_delay[player];
			return_flag = 1;
		}
	}
	return return_flag;
}

// FUNCTION: 0x4a5ae0
int ui_update_repeat2_timer(EVENT *ev)
{
	int player = ev->player_index;
	int return_flag = 0;

	repeat2_timer[player] -= frame_time;
	if (repeat2_timer[player] < 0.0f)
	{
		repeat2_timer[player] = MAX_REPEAT_DELAY;
		return_flag = 1;
	}
	return return_flag;
}

// FUNCTION: 0x4a5b30
int ui_update_repeat3_timer(EVENT *ev)
{
	int player = ev->player_index;
	int return_flag = 0;

	repeat3_timer[player] -= frame_time;
	if (repeat3_timer[player] < 0.0f)
	{
		repeat3_timer[player] = MAX_REPEAT_DELAY;
		return_flag = 1;
	}
	return return_flag;
}

// FUNCTION: 0x4a5b80
int get_race_uninitialised_or_ui_stage(void)
{
	int state = get_gameflow_race_state();
	int mode = get_gameflow_current_stage();

	if (state == 4 || (state != 4 && mode == 0x18))
		return 1;
	return 0;
}

// FUNCTION: 0x4a5bb0
int get_race_initialised(void)
{
	return get_gameflow_race_state() != 4;
}

// FUNCTION: 0x4a5bd0
int get_two_player_front_end_active(void)
{
	if (get_race_uninitialised_or_ui_stage() && get_two_player_ui_module_active())
		return 1;
	return 0;
}

// FUNCTION: 0x4a5bf0
int get_two_player_ui_module_active(void)
{
	int state;
	int type;
	int result = 0;

	get_player_race_running();
	get_gameflow_next_race_setup();
	get_gameflow_number_of_players();
	state = get_gameflow_gameflow_type();
	type = get_gameflow_current_ui_module_type();
	if (state == 3 && (type == UI_MODULE_MULTIPLAYER_MODE || type == UI_MODULE_CAR_SELECT || type == UI_MODULE_TRACK_SELECT
		|| type == UI_MODULE_RACE_OPTIONS || type == UI_MODULE_RACE_RESULTS || type == UI_MODULE_RACE_END))
		result = 1;
	if (type == UI_MODULE_OPTIONS_CONTROLS_BUTTON_CONFIG || type == UI_MODULE_OPTIONS_CONTROLS_TYPE
		|| type == UI_MODULE_OPTIONS_CONTROLS_STEERING_WHEEL)
	{
		if (get_gameflow_controller_options_player_index() == 1)
			result = 1;
	}
	return result;
}
