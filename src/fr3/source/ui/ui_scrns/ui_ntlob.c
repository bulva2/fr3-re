/* \fr3\source\ui\ui_scrns\ui_ntlob.c: the lobby of a network game (UI\NTLOB.UI): the session's settings on top, a bar for each player with
   number, name, car and status, and buttons for the car, the settings (server only) and starting the match. File name from its
   error messages; names are ours, after FR2's screen files. Original range 0x4ba790-0x4bb42e. */

#include <string.h>
#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include "../../database/db_car.h"
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <network.h>
#include <netgame.h>

#define NUMBER_OF_LOBBY_PLAYERS 6

extern void draw_thick_line(float x1, float y1, float x2, float y2, RGB_COLOUR colour, float thickness);
extern void leave_network_session(int tell_others);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern int get_network_session_maximum_players(NETWORK_SESSION *session);
extern int get_network_session_player_count(NETWORK_SESSION *session);
extern NETWORK_PLAYER *get_network_session_first_player(NETWORK_SESSION *session);
extern NETWORK_PLAYER *get_network_session_next_player(NETWORK_SESSION *session, NETWORK_PLAYER *player);
extern NETWORK_SESSION *get_network_race_session(void);
extern NETWORK_RACE_MACHINE *find_network_race_machine(NETWORK_MACHINE *network_machine);
extern void set_next_ui_module(int module);
extern int get_gameflow_current_ui_module_type(void);
extern void initialise_screen(UI_OBJECT *obj, int text, int a, int b);
extern void move_menubar(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern void go_to_main_menu(void);
extern void *get_car_livery_graphic(int car_id, int livery);
extern int get_ui_error_screen_drawable(void);
extern void activate_a_popup_box(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void deactivate_a_popup_box(void);
extern int is_a_popup_active(void);
extern void activate_a_loading_box(wchar_t *text);
extern void deactivate_a_loading_box(void);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);

void ui_net_lobby_screen_notify_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_screen_draw_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_select_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_button_highlighted_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_back_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_leave_function(UI_OBJECT *obj, int arg);
void ui_net_lobby_wait_for_session_end(UI_OBJECT *obj, int arg);
void ui_net_lobby_draw_lines(UI_OBJECT *obj, int arg);
void ui_net_lobby_position_info_bar(void);
void ui_net_lobby_position_player_bars(void);
void ui_net_lobby_hide_communicator_icons(void);
void ui_net_lobby_update(void);
void ui_net_lobby_clear_info(void);
void ui_net_lobby_update_info(void);
void ui_net_lobby_clear_player_bar(int index);
void ui_net_lobby_set_player_number(int index);
void ui_net_lobby_set_player_number_drawable(int index, int drawable);
void ui_net_lobby_update_player_bar(int index, NETWORK_PLAYER *player);
void *ui_net_lobby_get_car_graphic(NETWORK_RACE_MACHINE *machine);
void ui_net_lobby_get_player_status_string(NETWORK_RACE_MACHINE *machine, int size, wchar_t *text);

int ui_net_lobby_session_ended = 0;
int ntlob_unread_value = 0;
int ui_net_lobby_active = 1;
UI_OBJECT *ui_net_lobby_destroy_session_helper;
UI_OBJECT *ui_net_lobby_select_car_button;
float ui_net_lobby_line_y[NUMBER_OF_LOBBY_PLAYERS];
UI_OBJECT *ui_net_lobby_player_bar[NUMBER_OF_LOBBY_PLAYERS];
UI_OBJECT *ui_net_lobby_start_button;
UI_OBJECT *ui_net_lobby_settings_button;
NETWORK_SESSION *ui_net_lobby_session;
UI_OBJECT *ui_net_lobby_screen;

// FUNCTION: 0x4ba790
void initialise_ui_net_lobby_screens(void)
{
	UI_OBJECT *line_plotter;

	ui_net_lobby_screen = get_screen_ui_object(L"UI\\NTLOB.UI");
	fn_set_ui_object_function[ui_net_lobby_screen->type](ui_net_lobby_screen, ui_net_lobby_screen_notify_function);
	fn_set_ui_object_notify_on[ui_net_lobby_screen->type](ui_net_lobby_screen, 3);
	fn_set_ui_object_draw_function[ui_net_lobby_screen->type](ui_net_lobby_screen, ui_net_lobby_screen_draw_function);
	ui_net_lobby_position_info_bar();
	ui_net_lobby_position_player_bars();
	ui_net_lobby_select_car_button = get_ui_object(ui_net_lobby_screen, L"SELECT_CAR_BUTTON");
	fn_set_ui_object_highlighted_function[ui_net_lobby_select_car_button->type](ui_net_lobby_select_car_button,
		ui_net_lobby_button_highlighted_function);
	fn_set_ui_object_function[ui_net_lobby_select_car_button->type](ui_net_lobby_select_car_button, ui_net_lobby_select_function);
	ui_net_lobby_settings_button = get_ui_object(ui_net_lobby_screen, L"SETTINGS_BUTTON");
	fn_set_ui_object_highlighted_function[ui_net_lobby_settings_button->type](ui_net_lobby_settings_button,
		ui_net_lobby_button_highlighted_function);
	fn_set_ui_object_function[ui_net_lobby_settings_button->type](ui_net_lobby_settings_button, ui_net_lobby_select_function);
	ui_net_lobby_start_button = get_ui_object(ui_net_lobby_screen, L"START_MATCH_BUTTON");
	fn_set_ui_object_highlighted_function[ui_net_lobby_start_button->type](ui_net_lobby_start_button,
		ui_net_lobby_button_highlighted_function);
	fn_set_ui_object_function[ui_net_lobby_start_button->type](ui_net_lobby_start_button, ui_net_lobby_select_function);
	line_plotter = get_ui_object(ui_net_lobby_screen, L"LINE_PLOTER");
	fn_set_ui_object_draw_function[line_plotter->type](line_plotter, ui_net_lobby_draw_lines);
	ui_net_lobby_destroy_session_helper = get_ui_object(ui_net_lobby_screen, L"DESTROY_SESSION_HELPER_OBJECT");
}

// FUNCTION: 0x4ba8c0
UI_OBJECT *get_ui_net_lobby_screen(void)
{
	return ui_net_lobby_screen;
}

// FUNCTION: 0x4ba8d0
void ui_net_lobby_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		ui_net_lobby_session = get_network_race_session();
		if (!ui_net_lobby_session)
		{
			set_next_ui_module(UI_MODULE_NET_MENU);
			ui_net_lobby_active = 0;
			set_back_event_function_ptr(0);
		}
		else
		{
			switch (get_network_connection_type())
			{
				case NETWORK_CONNECTION_SERVER:
					fn_set_ui_object_drawable[ui_net_lobby_settings_button->type](ui_net_lobby_settings_button, 1);
					fn_set_ui_object_virtual_y[ui_net_lobby_settings_button->type](ui_net_lobby_settings_button, 0.749998f);
					fn_set_ui_object_virtual_y[ui_net_lobby_start_button->type](ui_net_lobby_start_button, 0.799997f);
					break;
				case NETWORK_CONNECTION_CLIENT:
					fn_set_ui_object_drawable[ui_net_lobby_settings_button->type](ui_net_lobby_settings_button, 0);
					fn_set_ui_object_virtual_y[ui_net_lobby_start_button->type](ui_net_lobby_start_button, 0.749998f);
					break;
				default:
#line 204 "\fr3\source\ui\ui_scrns\ui_ntlob.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("ui_ntlob.c : Not a valid network connection type");
					break;
			}
			set_ui_selected_object(ui_net_lobby_start_button);
			initialise_screen(obj, 0x387, 1, 1);
			set_ui_selected_object(ui_net_lobby_start_button);
			set_back_event_function_ptr(ui_net_lobby_back_function);
			ui_net_lobby_active = 1;
			ui_net_lobby_session_ended = 0;
			ntlob_unread_value = 0;
		}
	}
	else if (is_a_popup_active())
		deactivate_a_popup_box();
}

// FUNCTION: 0x4baa20
void ui_net_lobby_screen_draw_function(UI_OBJECT *obj, int arg)
{
	ui_net_lobby_update();
}

// FUNCTION: 0x4baa30
void ui_net_lobby_select_function(UI_OBJECT *obj, int arg)
{
	if (obj == ui_net_lobby_select_car_button)
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x26, 1);
		set_game_flow_ui_module_state(2);
	}
	else if (obj == ui_net_lobby_settings_button)
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x25, 1);
		set_game_flow_ui_module_state(2);
	}
	else if (obj == ui_net_lobby_start_button)
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x2a, 1);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4baab0
void ui_net_lobby_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	move_menubar(ui_net_lobby_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4baad0
void ui_net_lobby_back_function(UI_OBJECT *obj, int arg)
{
	if (get_network_connection_type() == NETWORK_CONNECTION_SERVER)
		activate_a_popup_box(get_text(0x40a), 1, ui_net_lobby_leave_function, 1);
	else
		activate_a_popup_box(get_text(0x56c), 1, ui_net_lobby_leave_function, 1);
	ui_net_lobby_active = 0;
	set_back_event_function_ptr(0);
}

// FUNCTION: 0x4bab10
void ui_net_lobby_leave_function(UI_OBJECT *obj, int arg)
{
	int button = fn_get_ui_object_item_number[obj->type](obj);
	int connection = get_network_connection_type();

	deactivate_a_popup_box();
	switch (button)
	{
		case 0x65:
			set_back_event_function_ptr(ui_net_lobby_back_function);
			ui_net_lobby_active = 1;
			break;
		case 0x64:
		default:
			leave_network_session(1);
			set_back_event_function_ptr(0);
			ui_net_lobby_active = 0;
			fn_set_ui_object_draw_function[ui_net_lobby_destroy_session_helper->type](ui_net_lobby_destroy_session_helper,
				ui_net_lobby_wait_for_session_end);
			if (connection == NETWORK_CONNECTION_SERVER)
				activate_a_loading_box(get_text(0x58a));
			else
				activate_a_loading_box(get_text(0x58b));
			break;
	}
}

// FUNCTION: 0x4babb0
void ui_net_lobby_wait_for_session_end(UI_OBJECT *obj, int arg)
{
	if (!get_current_network_session())
		ui_net_lobby_session_ended = 1;
	if (!get_ui_error_screen_drawable() && ui_net_lobby_session_ended)
	{
		deactivate_a_loading_box();
		go_to_main_menu();
		fn_set_ui_object_draw_function[obj->type](obj, 0);
	}
}

// FUNCTION: 0x4bac00
void ui_net_lobby_draw_lines(UI_OBJECT *obj, int arg)
{
	RGB_COLOUR colour;
	float thickness;
	float width;
	int i;

	width = (float)get_screen_width(main_screen);
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 50;
	thickness = get_screen_height(main_screen) * 0.001041f;
	for (i = 0; i < NUMBER_OF_LOBBY_PLAYERS; i++)
		draw_thick_line(0.0f, ui_net_lobby_line_y[i], width, ui_net_lobby_line_y[i], colour, thickness);
}

// FUNCTION: 0x4bac80
void ui_net_lobby_position_info_bar(void)
{
	UI_OBJECT *obj = get_ui_object(ui_net_lobby_screen, L"INFO_BAR");
	float y;

	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	y += fn_get_ui_object_virtual_y_size[obj->type](obj);
	ui_net_lobby_line_y[0] = get_screen_height(main_screen) * y;
	obj = get_ui_object(ui_net_lobby_screen, L"HOST_COMBO_INFO");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	obj = get_ui_object(ui_net_lobby_screen, L"HOST_COMBO_INFO2");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
}

// FUNCTION: 0x4bad10
void ui_net_lobby_position_player_bars(void)
{
	UI_OBJECT *obj;
	float y;
	wchar_t name[64];
	int line;
	int i;

	obj = get_ui_object(ui_net_lobby_screen, L"PLAYER_INFO_BAR_1");
	line = 1;
	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	for (i = 0; i < NUMBER_OF_LOBBY_PLAYERS; i++)
	{
		safe_swprintf(name, 64, L"PLAYER_INFO_BAR_%d", i + 1);
		ui_net_lobby_player_bar[i] = get_ui_object(ui_net_lobby_screen, name);
		fn_set_ui_object_virtual_y[ui_net_lobby_player_bar[i]->type](ui_net_lobby_player_bar[i], y);
		y += fn_get_ui_object_virtual_y_size[ui_net_lobby_player_bar[i]->type](ui_net_lobby_player_bar[i]);
		if (line < NUMBER_OF_LOBBY_PLAYERS)
			ui_net_lobby_line_y[line++] = get_screen_height(main_screen) * y;
		ui_net_lobby_set_player_number(i);
	}
	ui_net_lobby_hide_communicator_icons();
}

// FUNCTION: 0x4badf0
void ui_net_lobby_hide_communicator_icons(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_LOBBY_PLAYERS; i++)
	{
		UI_OBJECT *icon = get_ui_object(ui_net_lobby_player_bar[i], L"COMMUNICATOR_ICON");

		fn_set_ui_object_drawable[icon->type](icon, 0);
	}
}

// FUNCTION: 0x4bae20
void ui_net_lobby_update(void)
{
	NETWORK_PLAYER *player;
	int count;
	int number;
	int i;

	if (!ui_net_lobby_active)
		return;
	ui_net_lobby_clear_info();
	ui_net_lobby_update_info();
	for (i = 0; i < NUMBER_OF_LOBBY_PLAYERS; i++)
		ui_net_lobby_clear_player_bar(i);
	count = get_network_session_maximum_players(ui_net_lobby_session);
	for (i = 0; i < count; i++)
		ui_net_lobby_set_player_number_drawable(i, 1);
	number = get_network_session_player_count(ui_net_lobby_session);
	player = get_network_session_first_player(ui_net_lobby_session);
	for (i = 0; i < number; i++)
	{
		ui_net_lobby_update_player_bar(i, player);
		player = get_network_session_next_player(ui_net_lobby_session, player);
	}
}

// FUNCTION: 0x4baec0
void ui_net_lobby_clear_info(void)
{
	UI_OBJECT *obj;

	obj = get_ui_object(ui_net_lobby_screen, L"INFO_BAR");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(ui_net_lobby_screen, L"HOST_COMBO_INFO");
	fn_set_ui_object_text[obj->type](obj, L"");
}

// FUNCTION: 0x4baf00
void ui_net_lobby_update_info(void)
{
	wchar_t text[256];
	NETWORK_SESSION *session = get_network_race_session();
	UI_OBJECT *obj;
	int collision;

	get_network_connection_type();
	if (!session)
	{
		if (get_gameflow_current_ui_module_type() == UI_MODULE_NET_LOBBY)
			set_next_ui_module(UI_MODULE_NET_MENU);
		ui_net_lobby_active = 0;
		set_back_event_function_ptr(0);
		return;
	}
	collision = get_network_session_criteria(session, 3);
	obj = get_ui_object(ui_net_lobby_screen, L"INFO_BAR");
	safe_swprintf(text, 256, L"%s : %s", get_text(0x1d5),
		get_text(((DATABASE_TRACK *)(get_linked_list_element_from_id(get_track_database(), get_network_session_criteria(session, 0)) + 1))->text_enum));
	fn_set_ui_object_text[obj->type](obj, text);
	obj = get_ui_object(ui_net_lobby_screen, L"INFO_BAR2");
	safe_swprintf(text, 256, L"%s : %d", get_text(0x195), get_network_session_criteria(session, 4));
	fn_set_ui_object_text[obj->type](obj, text);
	obj = get_ui_object(ui_net_lobby_screen, L"HOST_COMBO_INFO");
	safe_swprintf(text, 256, L"%s : %s", get_text(0x1d1), get_text(car_group_info[get_network_session_criteria(session, 1)].car_group_enum));
	fn_set_ui_object_text[obj->type](obj, text);
	obj = get_ui_object(ui_net_lobby_screen, L"HOST_COMBO_INFO2");
	if (collision)
		safe_swprintf(text, 256, L"%s : %s", get_text(0x379), get_text(0x2ba));
	else
		safe_swprintf(text, 256, L"%s : %s", get_text(0x379), get_text(0x2b8));
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4bb0e0
void ui_net_lobby_clear_player_bar(int index)
{
	UI_OBJECT *bar = ui_net_lobby_player_bar[index];
	UI_OBJECT *obj;

	obj = get_ui_object(bar, L"NUMBER");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(bar, L"NAME");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(bar, L"CAR_TEXT");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(bar, L"CAR_ICON");
	fn_set_ui_object_texture_graphic[obj->type](obj, 0);
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(bar, L"STATUS");
	fn_set_ui_object_text[obj->type](obj, L"");
}

// FUNCTION: 0x4bb180
void ui_net_lobby_set_player_number(int index)
{
	wchar_t text[32];
	UI_OBJECT *obj = get_ui_object(ui_net_lobby_player_bar[index], L"NUMBER");

	safe_swprintf(text, 32, L"%d", index + 1);
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4bb1d0
void ui_net_lobby_set_player_number_drawable(int index, int drawable)
{
	UI_OBJECT *obj = get_ui_object(ui_net_lobby_player_bar[index], L"NUMBER");

	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4bb200
void ui_net_lobby_update_player_bar(int index, NETWORK_PLAYER *player)
{
	UI_OBJECT *bar = ui_net_lobby_player_bar[index];
	NETWORK_RACE_MACHINE *machine = find_network_race_machine(player->machine);
	wchar_t text[64];
	wchar_t car_text[32];
	UI_OBJECT *obj;
	UI_OBJECT *car_name;
	UI_OBJECT *car_icon;
	void *graphic;

	memset(car_text, 0, sizeof(car_text));
	obj = get_ui_object(bar, L"NUMBER");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(bar, L"NAME");
	safe_swprintf(text, 64, player->name);
	fn_set_ui_object_text[obj->type](obj, text);
	car_name = get_ui_object(bar, L"CAR_TEXT");
	car_icon = get_ui_object(bar, L"CAR_ICON");
	graphic = ui_net_lobby_get_car_graphic(machine);
	if (graphic)
	{
		fn_set_ui_object_texture_graphic[car_icon->type](car_icon, graphic);
		fn_set_ui_object_drawable[car_icon->type](car_icon, 1);
		fn_set_ui_object_text[car_name->type](car_name, L"");
		fn_set_ui_object_drawable[car_name->type](car_name, 0);
	}
	else
	{
		fn_set_ui_object_texture_graphic[car_icon->type](car_icon, 0);
		fn_set_ui_object_drawable[car_icon->type](car_icon, 0);
	}
	obj = get_ui_object(bar, L"STATUS");
	ui_net_lobby_get_player_status_string(machine, 64, text);
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4bb340
void *ui_net_lobby_get_car_graphic(NETWORK_RACE_MACHINE *machine)
{
	void *graphic = 0;

	if (machine->car_id != -1)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(get_linked_list_element_from_id(get_car_database(), machine->car_id) + 1);
		int i;

		for (i = 0; i < car->number_of_liveries; i++)
		{
			if (car->liveries[i].type == machine->livery)
				graphic = get_car_livery_graphic(machine->car_id, i);
		}
	}
	return graphic;
}

// FUNCTION: 0x4bb3c0
void ui_net_lobby_get_player_status_string(NETWORK_RACE_MACHINE *machine, int size, wchar_t *text)
{
	switch (machine->state)
	{
		case 1:
			safe_swprintf(text, size, L"%s", get_text(0x38b));
			break;
		case 2:
			safe_swprintf(text, size, L"%s", get_text(0x3f2));
			break;
		case 3:
			safe_swprintf(text, size, L"%s", get_text(0x38a));
			break;
		case 4:
			safe_swprintf(text, size, L"%s", get_text(0x389));
			break;
		case 5:
			safe_swprintf(text, size, L"%s", get_text(0x3f1));
			break;
		default:
#line 1260 "\fr3\source\ui\ui_scrns\ui_ntlob.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_ntlob.c : Unhandled appnet state type %d in function ui_net_lobby_get_player_status_string", machine->state);
			break;
	}
}
