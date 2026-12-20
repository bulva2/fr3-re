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
		case 0:
		case 55:
		case 65:
		default:
#line 547 "\fr3\source\ui\ui_inter.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown UI_MODULE type %d", type);
			return NULL;
		case 1:
		case 5:
		case 29:
			return func_4a9ec0();
		case 2:
			return func_4ac000();
		case 3:
		case 27:
			return func_4adc90();
		case 4:
			return get_ui_state_screen();
		case 6:
			return func_4aedc0();
		case 7:
			return func_4af0f0();
		case 8:
			return func_4b26b0();
		case 14:
			return func_4c41d0();
		case 9:
		case 21:
			return func_4b6ba0();
		case 10:
			return func_4d01a0();
		case 11:
		case 22:
			return func_4b5a60();
		case 12:
			return get_ui_drsel_screen();
		case 13:
		case 51:
			return get_ui_game_options_screen();
		case 15:
		case 16:
		case 17:
		case 18:
			return get_ui_file_screen();
		case 61:
			return get_ui_ford_screen();
		case 19:
			return get_ui_gamef_screen();
		case 20:
			return get_ui_multi_screen();
		case 23:
		case 52:
			return func_4b6240();
		case 24:
			return func_4b7310();
		case 25:
		case 26:
			return func_4b73d0();
		case 28:
		case 30:
			return func_4b9450();
		case 31:
			return func_4ba450();
		case 32:
			return func_4ba8c0();
		case 33:
			return func_4bb6f0();
		case 34:
			return func_4cd950();
		case 35:
		case 37:
		case 39:
		case 41:
			return get_ui_net_search_screen();
		case 36:
		case 68:
		case 69:
		case 70:
			return get_ui_cmpr_screen();
		case 38:
			return get_ui_net_game_settings_screen();
		case 40:
			return func_4ce700();
		case 42:
			return func_4bc230();
		case 43:
			return func_4a7dd0();
		case 44:
			return func_4c9d60();
		case 45:
			return func_4a8e70();
		case 46:
			return get_ui_player_screen();
		case 47:
			return func_4c84b0();
		case 48:
			return func_4b0db0();
		case 49:
			return func_4b0910();
		case 50:
			return func_4b1e10();
		case 53:
		case 54:
			return func_4bcd40();
		case 56:
			return get_ui_race_end_screen();
		case 57:
			return get_ui_race_options_screen();
		case 58:
			return func_4be080();
		case 59:
			return func_4c0710();
		case 60:
			return get_ui_freq_screen();
		case 62:
			return get_ui_start_screen();
		case 63:
			return func_4c4920();
		case 64:
			return func_4c5c90();
		case 66:
			return func_4cbea0();
		case 67:
			return func_4cbae0();
		case 71:
			return func_4cc4e0();
		case 72:
			return get_ui_endc_screen();
		case 73:
			return func_4cd1b0();
		case 74:
			return func_4cf350();
		case 75:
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
		case 25:
		case 26:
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
	if (type != 26 && type != 25)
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
