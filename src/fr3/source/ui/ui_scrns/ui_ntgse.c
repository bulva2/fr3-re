/* \fr3\source\ui\ui_scrns\ui_ntgse.c: the network game settings screen (UI\NTGSE.UI): car type, track type, collision and laps,
   chosen with left/right, then START_BUTTON hands them to the session search. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <safestr.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <network.h>
#include <ui_init.h>
#include <ui_funcs.h>

extern int get_gameflow_current_ui_module_type(void);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern LINKED_LIST *get_track_database(void);
extern int get_number_of_items_in_track_database(void);

#define NUM_NET_GAME_SETTINGS 7
#define NET_GAME_SETTING_CAR_TYPE 1
#define NET_GAME_SETTING_TRACK_TYPE 2
#define NET_GAME_SETTING_COLLISION 3

void net_game_settings_screen_notify_function(UI_OBJECT *obj, int arg);
void net_game_settings_button_highlighted_function(UI_OBJECT *obj, int arg);
void net_game_settings_select_function(UI_OBJECT *obj, int arg);
void create_net_game_settings_buttons(void);
void reset_net_game_settings(void);
void show_net_game_setting(int index, int show);
void set_net_game_setting_value(int index, int value);
int get_net_game_setting_value(int index);
UI_OBJECT *get_net_game_setting_value_object(UI_OBJECT *obj);
int get_net_game_setting_index(UI_OBJECT *obj);
void previous_net_game_setting_value(UI_OBJECT *obj);
void next_net_game_setting_value(UI_OBJECT *obj);
LINKED_LIST_ELEMENT *get_linked_list_element(LINKED_LIST *list, int index);

UI_OBJECT *net_game_settings_screen = 0;
wchar_t *net_game_setting_names[NUM_NET_GAME_SETTINGS] = {L"INVALID", L"CARTYPE", L"TRACKTYPE", L"COLLISION", L"LAPS", L"PUBLICSLOTS",
	L"PRIVATESLOTS"};
float net_game_unread_values[4]; /* nothing reads it */
UI_OBJECT *net_game_settings_buttons[NUM_NET_GAME_SETTINGS];
UI_OBJECT *net_game_settings_values[NUM_NET_GAME_SETTINGS];
UI_OBJECT *net_game_start_button;

// FUNCTION: 0x4cdf00
void initialise_ui_net_game_settings_screens(void)
{
	net_game_settings_screen = get_screen_ui_object(L"UI\\NTGSE.UI");
	fn_set_ui_object_function[net_game_settings_screen->type](net_game_settings_screen, net_game_settings_screen_notify_function);
	create_net_game_settings_buttons();
	net_game_start_button = get_ui_object(net_game_settings_screen, L"START_BUTTON");
	fn_set_ui_object_highlighted_function[net_game_start_button->type](net_game_start_button,
		net_game_settings_button_highlighted_function);
	fn_set_ui_object_function[net_game_start_button->type](net_game_start_button,
		net_game_settings_select_function);
}

// FUNCTION: 0x4cdf60
UI_OBJECT *get_ui_net_game_settings_screen(void)
{
	return net_game_settings_screen;
}

// FUNCTION: 0x4cdf70
void net_game_settings_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	reset_net_game_settings();
	net_game_settings_select_function(net_game_start_button, 0);
}

// FUNCTION: 0x4cdf90
void net_game_settings_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg && obj != net_game_start_button)
	{
		int direction = *(int *)arg;

		if (direction == 2)
			previous_net_game_setting_value(obj);
		if (direction == 3)
			next_net_game_setting_value(obj);
	}
	if (obj == net_game_start_button)
		move_menubar(net_game_settings_screen, obj, 0, 0, 0);
	else
	{
		UI_OBJECT *value = get_net_game_setting_value_object(obj);

		move_menubar(net_game_settings_screen, value, 1, 1, 1);
	}
}

// FUNCTION: 0x4ce000
void net_game_settings_select_function(UI_OBJECT *obj, int arg)
{
	if (obj != net_game_start_button)
	{
		fn_set_ui_object_state[obj->type](obj, 0);
		set_ui_selected_object(net_game_start_button);
	}
	else if (get_gameflow_current_ui_module_type() == UI_MODULE_NET_OPTI_SEARCH_SETTINGS)
	{
		int value;
		NETWORK_SESSION_SEARCH *search = get_network_race_search();

		set_network_session_search_criteria(search, 1, get_net_game_setting_value(1));
		value = get_net_game_setting_value(2);
		if (value != -1)
		{
			get_number_of_items_in_track_database();
			set_network_session_search_criteria(search, 0, ((DATABASE_TRACK *)(get_linked_list_element(get_track_database(), value) + 1))->track_id);
		}
		else
			set_network_session_search_criteria(search, 0, -1);
		set_network_session_search_criteria(search, 2, -1);
		set_network_session_search_criteria(search, 3, get_net_game_setting_value(3));
		set_game_flow_ui_module_state(2);
	}
	else
	{
#line 256 "\fr3\source\ui\ui_scrns\ui_ntgse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_ntgse.c : This is not a valid UI_MODULE_TYPE to enter the net game settings screen with");
	}
}

// FUNCTION: 0x4ce0f0
void create_net_game_settings_buttons(void)
{
	int i;
	wchar_t text[64];

	for (i = 1; i < NUM_NET_GAME_SETTINGS; i++)
	{
		net_game_settings_buttons[i] = get_ui_object(net_game_settings_screen, net_game_setting_names[i]);
		fn_set_ui_object_highlighted_function[net_game_settings_buttons[i]->type](net_game_settings_buttons[i],
			net_game_settings_button_highlighted_function);
		fn_set_ui_object_function[net_game_settings_buttons[i]->type](net_game_settings_buttons[i],
			net_game_settings_select_function);
		safe_swprintf(text, 64, L"%sNUMBER", net_game_setting_names[i]);
		net_game_settings_values[i] = get_ui_object(net_game_settings_screen, text);
	}
}

// FUNCTION: 0x4ce180
void reset_net_game_settings(void)
{
	int help_text;

	if (get_gameflow_current_ui_module_type() == UI_MODULE_NET_OPTI_SEARCH_SETTINGS)
	{
		int graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\NET\\NTSEA.PSD");

		fn_set_ui_object_texture_graphic_enum[net_game_settings_screen->type](net_game_settings_screen, graphic);
		show_net_game_setting(4, 0);
		show_net_game_setting(5, 0);
		show_net_game_setting(6, 0);
		show_net_game_setting(1, 1);
		show_net_game_setting(2, 1);
		show_net_game_setting(3, 1);
		set_net_game_setting_value(1, -1);
		set_net_game_setting_value(2, -1);
		set_net_game_setting_value(3, -1);
		fn_set_ui_object_virtual_y_start[net_game_start_button->type](net_game_start_button, 0.54209f);
		fn_set_ui_object_virtual_y_end[net_game_start_button->type](net_game_start_button, 0.54209f);
		fn_set_ui_object_text_enum[net_game_start_button->type](net_game_start_button, 0x377);
		help_text = 0x390;
	}
	else
	{
#line 339 "\fr3\source\ui\ui_scrns\ui_ntgse.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_ntgse.c : This is not a valid UI_MODULE_TYPE to enter the net game settings screen with");
	}
	initialise_screen(net_game_settings_screen, help_text, 1, 1);
	set_ui_selected_object(net_game_start_button);
}

// FUNCTION: 0x4ce2b0
void show_net_game_setting(int index, int show)
{
	fn_set_ui_object_drawable[net_game_settings_buttons[index]->type](net_game_settings_buttons[index], show);
	fn_set_ui_object_drawable[net_game_settings_values[index]->type](net_game_settings_values[index], show);
}

// FUNCTION: 0x4ce2e0
void set_net_game_setting_value(int index, int value)
{
	wchar_t text[64];

	switch (index)
	{
		case NET_GAME_SETTING_CAR_TYPE:
			if (value != -1)
				safe_swprintf(text, 64, L"%s", get_text(car_group_info[value].car_group_enum));
			else
				safe_swprintf(text, 64, L"%s", get_text(0x2a7));
			break;
		case NET_GAME_SETTING_TRACK_TYPE:
			if (value != -1)
			{
				get_number_of_items_in_track_database();
				safe_swprintf(text, 64, L"%s", get_text(((DATABASE_TRACK *)(get_linked_list_element(get_track_database(), value) + 1))->text_enum));
			}
			else
				safe_swprintf(text, 64, L"%s", get_text(0x2a7));
			break;
		case NET_GAME_SETTING_COLLISION:
			if (value == 0)
				safe_swprintf(text, 64, L"%s", get_text(0x2b8));
			else if (value <= 0)
				safe_swprintf(text, 64, L"%s", get_text(0xcc));
			else
				safe_swprintf(text, 64, L"%s", get_text(0x2ba));
			break;
	}
	fn_set_ui_object_text[net_game_settings_values[index]->type](net_game_settings_values[index], text);
	fn_set_ui_object_item_number[net_game_settings_values[index]->type](net_game_settings_values[index], value);
}

// FUNCTION: 0x4ce3b0
int get_net_game_setting_value(int index)
{
	return fn_get_ui_object_item_number[net_game_settings_values[index]->type](net_game_settings_values[index]);
}

// FUNCTION: 0x4ce3d0
UI_OBJECT *get_net_game_setting_value_object(UI_OBJECT *obj)
{
	int i;
	UI_OBJECT *value = 0;

	for (i = 1; i < NUM_NET_GAME_SETTINGS; i++)
	{
		if (obj == net_game_settings_buttons[i])
		{
			value = net_game_settings_values[i];
			break;
		}
	}
	return value;
}

// FUNCTION: 0x4ce410
int get_net_game_setting_index(UI_OBJECT *obj)
{
	int i;

	for (i = 1; i < NUM_NET_GAME_SETTINGS && obj != net_game_settings_buttons[i]; i++);
	return i;
}

// FUNCTION: 0x4ce440
void previous_net_game_setting_value(UI_OBJECT *obj)
{
	int index = get_net_game_setting_index(obj);
	int new_value;

	switch (index)
	{
		int count;
		int value;

		case NET_GAME_SETTING_CAR_TYPE:
			value = get_net_game_setting_value(index);
			if (value != -1)
			{
				if (value > 1)
					new_value = value - 1;
				else
					new_value = -1;
			}
			else
				new_value = 5;
			break;
		case NET_GAME_SETTING_TRACK_TYPE:
			count = get_number_of_items_in_track_database();
			value = get_net_game_setting_value(index);
			if (value > -1)
				new_value = value - 1;
			else
				new_value = count - 1;
			break;
		case NET_GAME_SETTING_COLLISION:
			value = get_net_game_setting_value(index);
			if (value == -1)
				new_value = 1;
			else
				new_value = value - 1;
			break;
		default:
#line 645 "\fr3\source\ui\ui_scrns\ui_ntgse.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_ntgse.c : NOT VALID BUTTON INDEX");
			break;
	}
	set_net_game_setting_value(index, new_value);
}

// FUNCTION: 0x4ce510
void next_net_game_setting_value(UI_OBJECT *obj)
{
	int index = get_net_game_setting_index(obj);
	int new_value;

	switch (index)
	{
		int count;
		int value;

		case NET_GAME_SETTING_CAR_TYPE:
			value = get_net_game_setting_value(index);
			if (value != -1)
			{
				if (value < 5)
					new_value = value + 1;
				else
					new_value = -1;
			}
			else
				new_value = 1;
			break;
		case NET_GAME_SETTING_TRACK_TYPE:
			count = get_number_of_items_in_track_database();
			value = get_net_game_setting_value(index);
			if (value < count - 1)
				new_value = value + 1;
			else
				new_value = -1;
			break;
		case NET_GAME_SETTING_COLLISION:
			value = get_net_game_setting_value(index);
			if (value == 1)
				new_value = -1;
			else
				new_value = value + 1;
			break;
		default:
#line 751 "\fr3\source\ui\ui_scrns\ui_ntgse.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_ntgse.c : NOT VALID BUTTON INDEX");
			break;
	}
	set_net_game_setting_value(index, new_value);
}

// FUNCTION: 0x4ce5b0
LINKED_LIST_ELEMENT *get_linked_list_element(LINKED_LIST *list, int index)
{
	LINKED_LIST_ELEMENT *element;
	int i;

	get_linked_list_number_of_elements(list);
	element = list->first_element;
	for (i = 0; i < index; i++)
		element = element->next;
	return element;
}
