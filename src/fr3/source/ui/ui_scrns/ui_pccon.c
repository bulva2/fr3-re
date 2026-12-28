/* \fr3\source\ui\ui_scrns\ui_pccon.c: the screen where the player sets the keys and buttons of the controls
   (UI\PCCON.UI). Names are ours. Original range 0x4c9bc0-0x4cb384. */

#include <stddef.h>
#include <debug.h>
#include <safestr.h>
#include <wstring.h>
#include <translat.h>
#include <dinput.h>
#include <control.h>
#include <ctrl_db.h>
#include <ev_push.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_msgbx.h>
#include <ui_funcs.h>

#define NUM_PCCON_BUTTONS 11
#define BUTTON_BRAKE 3
#define MAX_TEXT_LENGTH 32

#define CONTROLLER_MAPPING_DATABASE 4
#define CONTROLLER_MAPPING_CUSTOM 6
#define AXIS_THRESHOLD 0.1f

/* A key, button or axis set for an action. */
typedef struct CONTROL_BINDING_STRUCT
{
	CONTROL_TYPE control_type;
	int control_item_index;
	int key;
	float input_data;
	int action;
	struct CONTROL_BINDING_STRUCT *next;
} CONTROL_BINDING;

extern char *controller_action_names[];

extern int get_gameflow_controller_options_player_index(void);
extern void set_gameflow_auto_save_required(int x);
extern void set_driver_profile_controller_mapping_type(int player, int mapping);
extern int get_driver_profile_controller_mapping_type(int player);
extern CONTROL_BINDING *find_control_binding(int player, int set, int mapping, int action);
extern void set_user_defined_control(int player, int action, EVENT *event);
extern void get_controller_action_binding(int *index, int *button, GUID *guid, char *name);
extern int get_user_defined_mapping_count(int player);
extern int get_user_defined_mapping_index(int player);
extern void get_joystick_product(int i, GUID *guid);
extern int find_controller(GUID *guid);
extern void activate_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function,
	int custom_data, int pass_on);
extern void deactivate_global_input_event(int player_index, EVENT_TYPE event_type);

void pccon_screen_notify_function(UI_OBJECT *obj, int arg);
void pccon_button_highlighted_function(UI_OBJECT *obj, int arg);
void pccon_back_function(void);
void pccon_select_function(UI_OBJECT *obj, int arg);
void pccon_input_event(EVENT *event);
void update_pccon_screen(void);
void check_control_conflicts(int player, int set, int mapping);
void get_key_text(int key, wchar_t *buffer, int size);
void get_joystick_control_text(wchar_t *buffer, int size, int index, int button, float value);
void get_joystick_axis_text(int axis, int direction, wchar_t *buffer, int size);

/* the action of each button */
int pccon_button_action[NUM_PCCON_BUTTONS] = {0, 1, 10, 2, 8, 9, 6, 3, 7, 5, 4};
wchar_t *pccon_button_ids[NUM_PCCON_BUTTONS] = {L"Invalid", L"ACCELERATE", L"BOOST", L"BRAKE", L"STEERLEFT", L"STEERRIGHT",
	L"HANDBRAKE", L"CHANGECAMERA", L"REVERSECAMERA", L"GEARUP", L"GEARDOWN"};
int pccon_control_set = 0;
int pccon_conflict = 0;
int pccon_mapping = 0;
UI_OBJECT *pccon_screen = 0;
float pccon_axis_value[150];
int pccon_axis_unread[150];
int pccon_selected_button_index;
UI_OBJECT *pccon_value_object[NUM_PCCON_BUTTONS];
UI_OBJECT *pccon_button[NUM_PCCON_BUTTONS];

// FUNCTION: 0x4c9bc0
void initialise_ui_pc_controls_screens(void)
{
	wchar_t name[MAX_TEXT_LENGTH];
	int i;

	pccon_screen = get_screen_ui_object(L"UI\\PCCON.UI");
	fn_set_ui_object_function[pccon_screen->type](pccon_screen, pccon_screen_notify_function);
	fn_set_ui_object_notify_on[pccon_screen->type](pccon_screen, 3);
	for (i = 1; i < NUM_PCCON_BUTTONS; i++)
	{
		pccon_button[i] = get_ui_object(pccon_screen, pccon_button_ids[i]);
		safe_swprintf(name, MAX_TEXT_LENGTH, L"%s%s", pccon_button_ids[i], L"VALUE");
		pccon_value_object[i] = get_ui_object(pccon_screen, name);
		if (pccon_button[i])
		{
			fn_set_ui_object_item_number[pccon_button[i]->type](pccon_button[i], i);
			fn_set_ui_object_function[pccon_button[i]->type](pccon_button[i], pccon_select_function);
			fn_set_ui_object_highlighted_function[pccon_button[i]->type](pccon_button[i], pccon_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4c9ca0
void pccon_screen_notify_function(UI_OBJECT *obj, int arg)
{
	char name[MAX_TEXT_LENGTH];
	int player;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	player = get_gameflow_controller_options_player_index();
	pccon_control_set = 0;
	pccon_mapping = get_driver_profile_controller_mapping_type(player);
	set_menubar_icons_drawable(pccon_screen, 1, 1);
	set_ui_selected_object(pccon_button[BUTTON_BRAKE]);
	initialise_screen(obj, 0x1b1, 1, 1);
	initialise_help_bar_system(pccon_screen, 0x618);
	set_player_enum_for_next_push_events_only(player);
	safe_sprintf(name, MAX_TEXT_LENGTH, "PLYR %d Controller Events", player);
	push_events(ui_events, name);
	set_back_event_function_ptr(pccon_back_function);
}

// FUNCTION: 0x4c9d60
UI_OBJECT *get_ui_pc_controls_screen(void)
{
	return pccon_screen;
}

// FUNCTION: 0x4c9d70
void pccon_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	update_pccon_screen();
}

// FUNCTION: 0x4c9d80
void pccon_back_function(void)
{
	if (pccon_conflict && pccon_control_set)
		a_message_box(get_text(0x472));
	else
		set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4c9db0
void pccon_select_function(UI_OBJECT *obj, int arg)
{
	int player;
	int i;

	reset_ui_object(obj);
	player = get_gameflow_controller_options_player_index();
	pccon_selected_button_index = fn_get_ui_object_item_number[obj->type](obj);
	a_message_box_without_ok_button(get_text(0x413));
	for (i = 0; i < 150; i++)
		pccon_axis_unread[i] = 1;
	activate_global_input_event(player, EVENT_TYPE_ALWAYS, pccon_input_event, 0, 0);
	activate_global_input_event(player, EVENT_TYPE_PRESSED, pccon_input_event, 0, 0);
	push_events(consume_events, "Consume Events");
}

// FUNCTION: 0x4c9e40
void pccon_input_event(EVENT *event)
{
	int player = get_gameflow_controller_options_player_index();

	if (event->control_type == CONTROL_TYPE_JOYSTICK)
	{
		if (event->event_type == EVENT_TYPE_ALWAYS)
		{
			if (pccon_axis_unread[event->control_item_index])
			{
				pccon_axis_unread[event->control_item_index] = 0;
				pccon_axis_value[event->control_item_index] = event->input_data;
			}
			else if (pccon_axis_value[event->control_item_index] + -AXIS_THRESHOLD > event->input_data ||
				pccon_axis_value[event->control_item_index] + AXIS_THRESHOLD < event->input_data)
			{
				set_user_defined_control(event->player_index, pccon_button_action[pccon_selected_button_index], event);
				pccon_control_set = 1;
				deactivate_global_input_event(player, EVENT_TYPE_ALWAYS);
				deactivate_global_input_event(player, EVENT_TYPE_PRESSED);
				pop_events(consume_events);
				set_player_enum_for_next_push_events_only(player);
				deactivate_a_popup_box();
			}
		}
		else
		{
			set_user_defined_control(event->player_index, pccon_button_action[pccon_selected_button_index], event);
			pccon_control_set = 1;
			deactivate_global_input_event(player, EVENT_TYPE_ALWAYS);
			deactivate_global_input_event(player, EVENT_TYPE_PRESSED);
			pop_events(consume_events);
			set_player_enum_for_next_push_events_only(player);
			deactivate_a_popup_box();
		}
	}
	else if (event->control_type == CONTROL_TYPE_KEYBOARD)
	{
		if (event->event_type == EVENT_TYPE_PRESSED)
		{
			set_user_defined_control(event->player_index, pccon_button_action[pccon_selected_button_index], event);
			pccon_control_set = 1;
			deactivate_global_input_event(player, EVENT_TYPE_ALWAYS);
			deactivate_global_input_event(player, EVENT_TYPE_PRESSED);
			pop_events(consume_events);
			set_player_enum_for_next_push_events_only(player);
			deactivate_a_popup_box();
		}
	}
	if (pccon_control_set)
	{
		set_driver_profile_controller_mapping_type(player, CONTROLLER_MAPPING_CUSTOM);
		update_pccon_screen();
	}
	set_gameflow_auto_save_required(1);
}

// FUNCTION: 0x4c9ff0
void update_pccon_screen(void)
{
	wchar_t text[MAX_TEXT_LENGTH];
	GUID guid;
	int player = get_gameflow_controller_options_player_index();
	int controller;
	int set;
	int i;

	pccon_mapping = get_driver_profile_controller_mapping_type(player);
	set = get_user_defined_mapping_index(player);
	get_joystick_product(player, &guid);
	controller = find_controller(&guid);
	if (set == -1)
		set = get_user_defined_mapping_count(player);
	for (i = 1; i < NUM_PCCON_BUTTONS; i++)
	{
		int action;

		fn_set_ui_object_text[pccon_value_object[i]->type](pccon_value_object[i], L"");
		fn_set_ui_object_texture_graphic_enum[pccon_value_object[i]->type](pccon_value_object[i], 0);
		action = pccon_button_action[i];
		if (action)
		{
			if (pccon_mapping == CONTROLLER_MAPPING_DATABASE && !controller)
			{
				int button;
				int index;

				index = -1;
				button = -1;
				get_controller_action_binding(&index, &button, &guid, controller_action_names[action]);
				if (index > -1)
					get_joystick_control_text(text, MAX_TEXT_LENGTH, index, button, 0.0f);
				else
					safe_wcscpy(text, MAX_TEXT_LENGTH, L"-");
				fn_set_ui_object_text[pccon_value_object[i]->type](pccon_value_object[i], text);
			}
			else
			{
				CONTROL_BINDING *binding = find_control_binding(player, set, pccon_mapping, action);

				if (binding)
				{
					if (binding->control_type == CONTROL_TYPE_KEYBOARD)
					{
						if (binding->control_item_index == 0)
						{
							get_key_text(binding->key, text, MAX_TEXT_LENGTH);
							fn_set_ui_object_text[pccon_value_object[i]->type](pccon_value_object[i], text);
						}
					}
					else if (binding->control_type == CONTROL_TYPE_JOYSTICK)
					{
						get_joystick_control_text(text, MAX_TEXT_LENGTH, binding->control_item_index, binding->key,
							binding->input_data);
						fn_set_ui_object_text[pccon_value_object[i]->type](pccon_value_object[i], text);
					}
				}
			}
		}
		set_ui_object_in_sync_with_button(pccon_value_object[i], pccon_button[i]);
	}
	if (pccon_mapping == CONTROLLER_MAPPING_CUSTOM)
		check_control_conflicts(player, set, pccon_mapping);
}

// FUNCTION: 0x4ca1a0
void check_control_conflicts(int player, int set, int mapping)
{
	int i;

	pccon_conflict = 0;
	for (i = 1; i < NUM_PCCON_BUTTONS; i++)
	{
		fn_set_ui_object_font_colour[pccon_value_object[i]->type](pccon_value_object[i], ui_text_colour.r, ui_text_colour.g,
			ui_text_colour.b, ui_text_colour.a);
		if (pccon_button_action[i])
		{
			CONTROL_BINDING *binding = find_control_binding(player, set, mapping, pccon_button_action[i]);

			if (binding)
			{
				int j;

				for (j = i + 1; j < NUM_PCCON_BUTTONS; j++)
				{
					if (j != i)
					{
						CONTROL_BINDING *other = find_control_binding(player, set, mapping, pccon_button_action[j]);

						if (other && binding->control_type == other->control_type &&
							binding->control_item_index == other->control_item_index && binding->key == other->key)
						{
							int other_direction;
							int direction;

							if (binding->control_item_index == JOYSTICK_POV && binding->input_data != other->input_data)
							{
								direction = 1;
								other_direction = -1;
							}
							else
							{
								direction = 1;
								other_direction = 1;
							}
							if (direction == other_direction && binding->control_item_index >= JOYSTICK_POV)
							{
								pccon_conflict = 1;
								fn_set_ui_object_font_colour[pccon_value_object[i]->type](pccon_value_object[i], 0xad, 0x2c, 0x4b,
									0xff);
								fn_set_ui_object_font_colour[pccon_value_object[j]->type](pccon_value_object[j], 0xad, 0x2c, 0x4b,
									0xff);
							}
						}
					}
				}
			}
		}
	}
}

// FUNCTION: 0x4ca6b0
void get_key_text(int key, wchar_t *buffer, int size)
{
	switch (key)
	{
		case DIK_LSHIFT:
			safe_swprintf(buffer, size, L"%s", get_text(0x41f));
			break;
		case DIK_ESCAPE:
			safe_swprintf(buffer, size, L"%s", L"???");
			break;
		case DIK_RSHIFT:
			safe_swprintf(buffer, size, L"%s", get_text(0x424));
			break;
		case DIK_LCONTROL:
			safe_swprintf(buffer, size, L"%s", get_text(0x41e));
			break;
		case DIK_RCONTROL:
			safe_swprintf(buffer, size, L"%s", get_text(0x423));
			break;
		case DIK_BACK:
			safe_swprintf(buffer, size, L"%s", get_text(0x416));
			break;
		case DIK_TAB:
			safe_swprintf(buffer, size, L"%s", get_text(0x426));
			break;
		case DIK_RETURN:
			safe_swprintf(buffer, size, L"%s", get_text(0x422));
			break;
		case DIK_SPACE:
			safe_swprintf(buffer, size, L"%s", get_text(0x425));
			break;
		case DIK_CAPITAL:
			safe_swprintf(buffer, size, L"%s", get_text(0x417));
			break;
		case DIK_PRIOR:
			safe_swprintf(buffer, size, L"%s", get_text(0x421));
			break;
		case DIK_NEXT:
			safe_swprintf(buffer, size, L"%s", get_text(0x420));
			break;
		case DIK_END:
			safe_swprintf(buffer, size, L"%s", get_text(0x419));
			break;
		case DIK_INSERT:
			safe_swprintf(buffer, size, L"%s", get_text(0x41c));
			break;
		case DIK_DELETE:
			safe_swprintf(buffer, size, L"%s", get_text(0x418));
			break;
		case DIK_HOME:
			safe_swprintf(buffer, size, L"%s", get_text(0x41b));
			break;
		case DIK_LMENU:
			safe_swprintf(buffer, size, L"%s", get_text(0x414));
			break;
		case DIK_RMENU:
			safe_swprintf(buffer, size, L"%s", get_text(0x415));
			break;
		case DIK_UP:
			safe_swprintf(buffer, size, L"%s", get_text(0x42a));
			break;
		case DIK_DOWN:
			safe_swprintf(buffer, size, L"%s", get_text(0x42b));
			break;
		case DIK_LEFT:
			safe_swprintf(buffer, size, L"%s", get_text(0x42c));
			break;
		case DIK_RIGHT:
			safe_swprintf(buffer, size, L"%s", get_text(0x42d));
			break;
		case DIK_1:
			safe_swprintf(buffer, size, L"%s", L"1");
			break;
		case DIK_2:
			safe_swprintf(buffer, size, L"%s", L"2");
			break;
		case DIK_3:
			safe_swprintf(buffer, size, L"%s", L"3");
			break;
		case DIK_4:
			safe_swprintf(buffer, size, L"%s", L"4");
			break;
		case DIK_5:
			safe_swprintf(buffer, size, L"%s", L"5");
			break;
		case DIK_6:
			safe_swprintf(buffer, size, L"%s", L"6");
			break;
		case DIK_7:
			safe_swprintf(buffer, size, L"%s", L"7");
			break;
		case DIK_8:
			safe_swprintf(buffer, size, L"%s", L"8");
			break;
		case DIK_9:
			safe_swprintf(buffer, size, L"%s", L"9");
			break;
		case DIK_0:
			safe_swprintf(buffer, size, L"%s", L"0");
			break;
		case DIK_MINUS:
			safe_swprintf(buffer, size, L"%s", L"-");
			break;
		case DIK_EQUALS:
			safe_swprintf(buffer, size, L"%s", L"=");
			break;
		case DIK_Q:
			safe_swprintf(buffer, size, L"%s", L"Q");
			break;
		case DIK_W:
			safe_swprintf(buffer, size, L"%s", L"W");
			break;
		case DIK_E:
			safe_swprintf(buffer, size, L"%s", L"E");
			break;
		case DIK_R:
			safe_swprintf(buffer, size, L"%s", L"R");
			break;
		case DIK_T:
			safe_swprintf(buffer, size, L"%s", L"T");
			break;
		case DIK_Y:
			safe_swprintf(buffer, size, L"%s", L"Y");
			break;
		case DIK_U:
			safe_swprintf(buffer, size, L"%s", L"U");
			break;
		case DIK_I:
			safe_swprintf(buffer, size, L"%s", L"I");
			break;
		case DIK_O:
			safe_swprintf(buffer, size, L"%s", L"O");
			break;
		case DIK_P:
			safe_swprintf(buffer, size, L"%s", L"P");
			break;
		case DIK_LBRACKET:
			safe_swprintf(buffer, size, L"%s", L"(");
			break;
		case DIK_RBRACKET:
			safe_swprintf(buffer, size, L"%s", L")");
			break;
		case DIK_A:
			safe_swprintf(buffer, size, L"%s", L"A");
			break;
		case DIK_S:
			safe_swprintf(buffer, size, L"%s", L"S");
			break;
		case DIK_D:
			safe_swprintf(buffer, size, L"%s", L"D");
			break;
		case DIK_F:
			safe_swprintf(buffer, size, L"%s", L"F");
			break;
		case DIK_G:
			safe_swprintf(buffer, size, L"%s", L"G");
			break;
		case DIK_H:
			safe_swprintf(buffer, size, L"%s", L"H");
			break;
		case DIK_J:
			safe_swprintf(buffer, size, L"%s", L"J");
			break;
		case DIK_K:
			safe_swprintf(buffer, size, L"%s", L"K");
			break;
		case DIK_L:
			safe_swprintf(buffer, size, L"%s", L"L");
			break;
		case DIK_SEMICOLON:
			safe_swprintf(buffer, size, L"%s", L";");
			break;
		case DIK_APOSTROPHE:
			safe_swprintf(buffer, size, L"%s", L"'");
			break;
		case DIK_GRAVE:
			safe_swprintf(buffer, size, L"%s", L"`");
			break;
		case DIK_BACKSLASH:
			safe_swprintf(buffer, size, L"%s", L"/");
			break;
		case DIK_Z:
			safe_swprintf(buffer, size, L"%s", L"Z");
			break;
		case DIK_X:
			safe_swprintf(buffer, size, L"%s", L"X");
			break;
		case DIK_C:
			safe_swprintf(buffer, size, L"%s", L"C");
			break;
		case DIK_V:
			safe_swprintf(buffer, size, L"%s", L"V");
			break;
		case DIK_B:
			safe_swprintf(buffer, size, L"%s", L"B");
			break;
		case DIK_N:
			safe_swprintf(buffer, size, L"%s", L"N");
			break;
		case DIK_M:
			safe_swprintf(buffer, size, L"%s", L"M");
			break;
		case DIK_COMMA:
			safe_swprintf(buffer, size, L"%s", L",");
			break;
		case DIK_PERIOD:
			safe_swprintf(buffer, size, L"%s", L".");
			break;
		case DIK_SLASH:
			safe_swprintf(buffer, size, L"%s", L"\\");
			break;
		case DIK_MULTIPLY:
			safe_swprintf(buffer, size, L"%s", L"*");
			break;
		case DIK_AT:
			safe_swprintf(buffer, size, L"%s", L"@");
			break;
		case DIK_COLON:
			safe_swprintf(buffer, size, L"%s", L":");
			break;
		case DIK_UNDERLINE:
			safe_swprintf(buffer, size, L"%s", L"_");
			break;
		case DIK_SUBTRACT:
			safe_swprintf(buffer, size, L"%s", L"-");
			break;
		case DIK_ADD:
			safe_swprintf(buffer, size, L"%s", L"+");
			break;
		case DIK_F1:
			safe_swprintf(buffer, size, L"%s", L"F1");
			break;
		case DIK_F2:
			safe_swprintf(buffer, size, L"%s", L"F2");
			break;
		case DIK_F3:
			safe_swprintf(buffer, size, L"%s", L"F3");
			break;
		case DIK_F4:
			safe_swprintf(buffer, size, L"%s", L"F4");
			break;
		case DIK_F5:
			safe_swprintf(buffer, size, L"%s", L"F5");
			break;
		case DIK_F6:
			safe_swprintf(buffer, size, L"%s", L"F6");
			break;
		case DIK_F7:
			safe_swprintf(buffer, size, L"%s", L"F7");
			break;
		case DIK_F8:
			safe_swprintf(buffer, size, L"%s", L"F8");
			break;
		case DIK_F9:
			safe_swprintf(buffer, size, L"%s", L"F9");
			break;
		case DIK_F10:
			safe_swprintf(buffer, size, L"%s", L"F10");
			break;
		case DIK_F11:
			safe_swprintf(buffer, size, L"%s", L"F11");
			break;
		case DIK_F12:
			safe_swprintf(buffer, size, L"%s", L"F12");
			break;
		case DIK_F13:
			safe_swprintf(buffer, size, L"%s", L"F13");
			break;
		case DIK_F14:
			safe_swprintf(buffer, size, L"%s", L"F14");
			break;
		case DIK_F15:
			safe_swprintf(buffer, size, L"%s", L"F15");
			break;
		case DIK_NUMLOCK:
			safe_swprintf(buffer, size, L"%s", L"Numlock");
			break;
		case DIK_SCROLL:
			safe_swprintf(buffer, size, L"%s", L"Scroll");
			break;
		case DIK_NUMPAD7:
			safe_swprintf(buffer, size, L"%s", L"Numpad7");
			break;
		case DIK_NUMPAD8:
			safe_swprintf(buffer, size, L"%s", L"Numpad8");
			break;
		case DIK_NUMPAD9:
			safe_swprintf(buffer, size, L"%s", L"Numpad9");
			break;
		case DIK_NUMPAD4:
			safe_swprintf(buffer, size, L"%s", L"Numpad4");
			break;
		case DIK_NUMPAD5:
			safe_swprintf(buffer, size, L"%s", L"Numpad5");
			break;
		case DIK_NUMPAD6:
			safe_swprintf(buffer, size, L"%s", L"Numpad6");
			break;
		case DIK_NUMPAD1:
			safe_swprintf(buffer, size, L"%s", L"Numpad1");
			break;
		case DIK_NUMPAD2:
			safe_swprintf(buffer, size, L"%s", L"Numpad2");
			break;
		case DIK_NUMPAD3:
			safe_swprintf(buffer, size, L"%s", L"Numpad3");
			break;
		case DIK_NUMPAD0:
			safe_swprintf(buffer, size, L"%s", L"Numpad0");
			break;
		case DIK_DECIMAL:
			safe_swprintf(buffer, size, L"%s", L"DECIMAL");
			break;
		case DIK_OEM_102:
			safe_swprintf(buffer, size, L"%s", L"OEM_102");
			break;
		case DIK_KANA:
			safe_swprintf(buffer, size, L"%s", L"KANA");
			break;
		case DIK_ABNT_C1:
			safe_swprintf(buffer, size, L"%s", L"ABNT_C1");
			break;
		case DIK_CONVERT:
			safe_swprintf(buffer, size, L"%s", L"CONVERT");
			break;
		case DIK_NOCONVERT:
			safe_swprintf(buffer, size, L"%s", L"NOCONVERT");
			break;
		case DIK_YEN:
			safe_swprintf(buffer, size, L"%s", L"YEN");
			break;
		case DIK_ABNT_C2:
			safe_swprintf(buffer, size, L"%s", L"ABNT_C2");
			break;
		case DIK_KANJI:
			safe_swprintf(buffer, size, L"%s", L"KANJI");
			break;
		case DIK_STOP:
			safe_swprintf(buffer, size, L"%s", L"STOP");
			break;
		case DIK_AX:
			safe_swprintf(buffer, size, L"%s", L"AX");
			break;
		case DIK_UNLABELED:
			safe_swprintf(buffer, size, L"%s", L"UNLABELED");
			break;
		case DIK_NUMPADENTER:
			safe_swprintf(buffer, size, L"%s", L"NUMPADENTER");
			break;
		case DIK_NUMPADCOMMA:
			safe_swprintf(buffer, size, L"%s", L"NUMPADCOMMA");
			break;
		case DIK_DIVIDE:
			safe_swprintf(buffer, size, L"%s", L"DIVIDE");
			break;
		case DIK_LWIN:
			safe_swprintf(buffer, size, L"%s", L"LWIN");
			break;
		case DIK_RWIN:
			safe_swprintf(buffer, size, L"%s", L"RWIN");
			break;
		case DIK_APPS:
			safe_swprintf(buffer, size, L"%s", L"APPS");
			break;
		default:
			safe_swprintf(buffer, size, L"%s", L"?");
			break;
	}
}

// FUNCTION: 0x4cb1f0
void get_joystick_control_text(wchar_t *buffer, int size, int index, int button, float value)
{
	switch (index)
	{
		case JOYSTICK_X_AXIS:
		case JOYSTICK_Y_AXIS:
		case JOYSTICK_Z_AXIS:
		case JOYSTICK_X_ROTATION_AXIS:
		case JOYSTICK_Y_ROTATION_AXIS:
		case JOYSTICK_Z_ROTATION_AXIS:
		case JOYSTICK_SLIDER_1:
		case JOYSTICK_SLIDER_2:
			get_joystick_axis_text(index, 0, buffer, size);
			break;
		case JOYSTICK_BUTTONS:
			safe_swprintf(buffer, size, L"BUTTON %d", button + 1);
			break;
		case JOYSTICK_POV:
			safe_swprintf(buffer, size, L"POV %d", (int)value);
			break;
		default:
#line 849 "\fr3\source\ui\ui_scrns\ui_pccon.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid joystick control sub type");
			break;
	}
}

// FUNCTION: 0x4cb2a0
void get_joystick_axis_text(int axis, int direction, wchar_t *buffer, int size)
{
	wchar_t text[MAX_TEXT_LENGTH];

	switch (axis)
	{
		case JOYSTICK_X_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd2));
			break;
		case JOYSTICK_Y_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd3));
			break;
		case JOYSTICK_Z_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd4));
			break;
		case JOYSTICK_X_ROTATION_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd5));
			break;
		case JOYSTICK_Y_ROTATION_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd6));
			break;
		case JOYSTICK_Z_ROTATION_AXIS:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0xd7));
			break;
		case JOYSTICK_SLIDER_1:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0x473));
			break;
		case JOYSTICK_SLIDER_2:
			safe_swprintf(text, MAX_TEXT_LENGTH, L"%s", get_text(0x474));
			break;
		default:
#line 915 "\fr3\source\ui\ui_scrns\ui_pccon.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled axis type to get text %d", axis);
			break;
	}
	if (direction < 0)
		safe_swprintf(buffer, MAX_TEXT_LENGTH, L"%s %s", text, L"-");
	else if (direction > 0)
		safe_swprintf(buffer, MAX_TEXT_LENGTH, L"%s %s", text, L"+");
	else
		safe_swprintf(buffer, MAX_TEXT_LENGTH, L"%s", text);
}
