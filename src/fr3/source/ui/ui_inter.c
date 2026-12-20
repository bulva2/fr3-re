/* \fr3\source\ui\ui_inter.c: starting and stopping UI modules (screens). Names are FR2's; UI module types are numbers
   until their enum is known (FR3 has 75, FR2's UI_MODULE_TYPE fewer). */

#include <debug.h>
#include <ev_push.h>
#include <ui_object.h>
#include <ui_scrns.h>
#include <ui_inter.h>

extern void func_4a5430(void);
extern void func_4a59f0(void (*function)(void));
extern void func_4b7700(float a, int b);
extern void func_4b7760(void);

int game_flow_ui_module_state = UI_MODULE_STATE_STOPPED;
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
		case UI_MODULE_55:
		case UI_MODULE_65:
		default:
#line 547 "\fr3\source\ui\ui_inter.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown UI_MODULE type %d", type);
			return NULL;
		case UI_MODULE_CAR_SELECT:
		case UI_MODULE_5:
		case UI_MODULE_29:
			return func_4a9ec0();
		case UI_MODULE_CHALLENGE_SELECT:
			return func_4ac000();
		case UI_MODULE_COLLECTION_MODE:
		case UI_MODULE_27:
			return func_4adc90();
		case UI_MODULE_COLLECTION_STATUS:
			return get_ui_state_screen();
		case UI_MODULE_6:
			return func_4aedc0();
		case UI_MODULE_7:
			return func_4af0f0();
		case UI_MODULE_DRIVER_DETAILS:
			return func_4b26b0();
		case UI_MODULE_DRIVER_STATS:
			return func_4c41d0();
		case UI_MODULE_DRIVER_NAME_ENTRY:
		case UI_MODULE_HIGH_SCORE_NAME_ENTRY:
			return func_4b6ba0();
		case UI_MODULE_DRIVER_RATING:
			return func_4d01a0();
		case UI_MODULE_DRIVER_RECORDS:
		case UI_MODULE_HIGH_SCORE_TABLE:
			return func_4b5a60();
		case UI_MODULE_DRIVER_SELECT:
			return get_ui_drsel_screen();
		case UI_MODULE_DRIVER_SETTINGS:
		case UI_MODULE_OPTIONS_GAME:
			return get_ui_game_options_screen();
		case UI_MODULE_15:
		case UI_MODULE_16:
		case UI_MODULE_17:
		case UI_MODULE_18:
			return get_ui_file_screen();
		case UI_MODULE_61:
			return get_ui_ford_screen();
		case UI_MODULE_GAME_FLOW:
			return get_ui_gamef_screen();
		case UI_MODULE_20:
			return get_ui_multi_screen();
		case UI_MODULE_INSTRUCTIONS:
		case UI_MODULE_PAUSE_INSTRUCTIONS:
			return func_4b6240();
		case UI_MODULE_LANGUAGE:
			return func_4b7310();
		case UI_MODULE_LOADING_ATTRACT_MODE:
		case UI_MODULE_LOADING_RACE:
			return func_4b73d0();
		case UI_MODULE_28:
		case UI_MODULE_30:
			return func_4b9450();
		case UI_MODULE_31:
			return func_4ba450();
		case UI_MODULE_32:
			return func_4ba8c0();
		case UI_MODULE_33:
			return func_4bb6f0();
		case UI_MODULE_34:
			return func_4cd950();
		case UI_MODULE_35:
		case UI_MODULE_37:
		case UI_MODULE_39:
		case UI_MODULE_41:
			return get_ui_net_search_screen();
		case UI_MODULE_36:
		case UI_MODULE_68:
		case UI_MODULE_69:
		case UI_MODULE_70:
			return get_ui_cmpr_screen();
		case UI_MODULE_NET_GAME_SETTINGS:
			return get_ui_net_game_settings_screen();
		case UI_MODULE_40:
			return func_4ce700();
		case UI_MODULE_OPTIONS:
			return func_4bc230();
		case UI_MODULE_OPTIONS_AUDIO:
			return func_4a7dd0();
		case UI_MODULE_44:
			return func_4c9d60();
		case UI_MODULE_45:
			return func_4a8e70();
		case UI_MODULE_OPTIONS_CONTROLS_PLAYER:
			return get_ui_player_screen();
		case UI_MODULE_47:
			return func_4c84b0();
		case UI_MODULE_48:
			return func_4b0db0();
		case UI_MODULE_49:
			return func_4b0910();
		case UI_MODULE_50:
			return func_4b1e10();
		case UI_MODULE_PAUSE_OPTIONS_PLAYER_1:
		case UI_MODULE_PAUSE_OPTIONS_PLAYER_2:
			return func_4bcd40();
		case UI_MODULE_RACE_END:
			return get_ui_race_end_screen();
		case UI_MODULE_RACE_OPTIONS:
			return get_ui_race_options_screen();
		case UI_MODULE_58:
			return func_4be080();
		case UI_MODULE_59:
			return func_4c0710();
		case UI_MODULE_60:
			return get_ui_freq_screen();
		case UI_MODULE_START:
			return get_ui_start_screen();
		case UI_MODULE_63:
			return func_4c4920();
		case UI_MODULE_64:
			return func_4c5c90();
		case UI_MODULE_66:
			return func_4cbea0();
		case UI_MODULE_67:
			return func_4cbae0();
		case UI_MODULE_71:
			return func_4cc4e0();
		case UI_MODULE_72:
			return get_ui_endc_screen();
		case UI_MODULE_73:
			return func_4cd1b0();
		case UI_MODULE_74:
			return func_4cf350();
		case UI_MODULE_75:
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
			func_4b7700(0.0f, 1);
			break;
		default:
			push_stop_events();
			push_events(func_4a5430, "UI Events");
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

	set_game_flow_ui_module_state(UI_MODULE_STATE_STOPPED);
	func_4a59f0(0);
	if (type != UI_MODULE_LOADING_RACE && type != UI_MODULE_LOADING_ATTRACT_MODE)
		pop_to_stop_events();
	else
		func_4b7760();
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
