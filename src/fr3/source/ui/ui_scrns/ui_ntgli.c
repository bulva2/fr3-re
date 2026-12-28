/* \fr3\source\ui\ui_scrns\: the games found by a network search (UI\NTGLI.UI): ten of them, with the settings of the highlighted
   one. The file's name and the names in it are ours. Original range 0x4ce5e0-0x4cf25f. */

#include <safestr.h>
#include <rgb.h>
#include <colour.h>
#include <screen.h>
#include <gamepool.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <network.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_funcs.h>
#include <line.h>

#define NUM_GAMES 10
#define NUM_LINES 11
#define LINE_THICKNESS 0.001041f

extern LINKED_LIST *get_track_database(void);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern int get_network_session_number_of_players(NETWORK_SESSION *session);
extern int get_network_session_maximum_players(NETWORK_SESSION *session);
extern wchar_t *get_network_session_name(NETWORK_SESSION *session);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_next_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session);
extern void start_network_race(void);
extern void set_network_race_session(NETWORK_SESSION *session);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void join_network_race_session(int a);
extern void set_next_ui_module(int state);
extern void *get_enter_graphic(void);

void net_game_list_notify_function(UI_OBJECT *obj, int arg);
void net_game_list_highlighted_function(UI_OBJECT *obj, int arg);
void net_game_list_select_function(UI_OBJECT *obj, int arg);
void net_game_list_back_function(UI_OBJECT *obj, int arg);
void net_game_list_draw_function(UI_OBJECT *obj, int arg);
void set_net_game_list_info_positions(void);
void set_net_game_list_positions(void);
void initialise_net_game_list_bar(void);
void reset_net_game_list_bar(void);
void update_net_game_list(void);
void set_net_game_list_game(int i, NETWORK_SESSION *session);
void move_net_game_list_selection(int direction);
void set_net_game_list_colours(UI_OBJECT *obj, int selected);
void update_net_game_list_info(UI_OBJECT *obj);
void clear_net_game_list_game(UI_OBJECT *obj);
void set_net_game_list_bar_position(void);

UI_OBJECT *net_game_list_screen = 0;
UI_OBJECT *game_list_info[NUM_GAMES];
float game_list_lines[NUM_LINES];
RGB_COLOUR game_list_normal_text_colour;
RGB_COLOUR game_list_normal_background_colour;
RGB_COLOUR game_list_selected_text_colour;
RGB_COLOUR game_list_selected_background_colour;
int game_list_selection;

// FUNCTION: 0x4ce5e0
void initialise_ui_net_game_list_screens(void)
{
	UI_OBJECT *obj;

	net_game_list_screen = get_screen_ui_object(L"UI\\NTGLI.UI");
	fn_set_ui_object_function[net_game_list_screen->type](net_game_list_screen, net_game_list_notify_function);
	set_net_game_list_info_positions();
	set_net_game_list_positions();
	initialise_net_game_list_bar();
	obj = get_ui_object(net_game_list_screen, L"STATUS_INFO");
	fn_set_ui_object_highlighted_function[obj->type](obj, net_game_list_highlighted_function);
	fn_set_ui_object_function[obj->type](obj, net_game_list_select_function);
	game_list_normal_background_colour.r = 0;
	game_list_normal_background_colour.g = 0;
	game_list_normal_background_colour.b = 0;
	game_list_normal_background_colour.a = 0;
	obj = get_ui_object(net_game_list_screen, L"PLUG_ICON");
	fn_set_ui_object_clear[obj->type](obj, 1);
	fn_set_ui_object_drawable[obj->type](obj, 0);
	game_list_normal_text_colour.r = 206;
	game_list_normal_text_colour.g = 206;
	game_list_normal_text_colour.b = 206;
	game_list_normal_text_colour.a = 255;
	game_list_selected_background_colour.r = 255;
	game_list_selected_background_colour.g = 249;
	game_list_selected_background_colour.b = 135;
	game_list_selected_background_colour.a = 77;
	game_list_selected_text_colour.r = 0;
	game_list_selected_text_colour.g = 0;
	game_list_selected_text_colour.b = 0;
	game_list_selected_text_colour.a = 255;
	obj = get_ui_object(net_game_list_screen, L"LINE_PLOTER");
	fn_set_ui_object_draw_function[obj->type](obj, net_game_list_draw_function);
}

// FUNCTION: 0x4ce700
UI_OBJECT *get_ui_net_game_list_screen(void)
{
	return net_game_list_screen;
}

// FUNCTION: 0x4ce710
void net_game_list_notify_function(UI_OBJECT *obj, int arg)
{
	int i;
	UI_OBJECT *title;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	initialise_race_screen(obj, 0, 0);
	title = get_ui_object(obj, L"TITLE");
	fn_set_ui_object_text_enum[title->type](title, 0x375);
	reset_net_game_list_bar();
	update_net_game_list();
	for (i = 0; i < NUM_GAMES; i++)
		set_net_game_list_colours(game_list_info[i], 0);
	game_list_selection = 0;
	set_net_game_list_colours(game_list_info[0], 1);
	update_net_game_list_info(game_list_info[0]);
	set_net_game_list_bar_position();
	set_ui_selected_object(get_ui_object(net_game_list_screen, L"STATUS_INFO"));
	set_back_event_function_ptr(net_game_list_back_function);
}

// FUNCTION: 0x4ce7c0
void net_game_list_highlighted_function(UI_OBJECT *obj, int arg)
{
	int *direction = (int *)arg;

	if (direction)
		move_net_game_list_selection(*direction);
}

// FUNCTION: 0x4ce7d0
void net_game_list_select_function(UI_OBJECT *obj, int arg)
{
	set_network_race_session((NETWORK_SESSION *)fn_get_ui_object_item_number[game_list_info[game_list_selection]->type](
		game_list_info[game_list_selection]));
	join_network_race_session(0);
	start_network_race();
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4ce800
void net_game_list_back_function(UI_OBJECT *obj, int arg)
{
	set_back_event_function_ptr(0);
	set_next_ui_module(0x21);
}

// FUNCTION: 0x4ce820
void net_game_list_draw_function(UI_OBJECT *obj, int arg)
{
	int i;
	RGB_COLOUR colour;
	float thickness;
	float width;

	width = get_screen_width(main_screen);
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 255;
	thickness = get_screen_height(main_screen) * LINE_THICKNESS;
	for (i = 0; i < NUM_LINES; i++)
		draw_thick_line(0.0f, game_list_lines[i], width, game_list_lines[i], colour, thickness);
}

// FUNCTION: 0x4ce8a0
void set_net_game_list_info_positions(void)
{
	UI_OBJECT *obj;
	float y;
	float y_size;
	float top;
	float height;

	obj = get_ui_object(net_game_list_screen, L"STATUS_INFO");
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	y += y_size;
	top = fn_get_ui_object_virtual_y[obj->type](obj);
	fn_set_ui_object_clear[obj->type](obj, 1);
	game_list_lines[0] = get_screen_height(main_screen) * y;
	obj = get_ui_object(net_game_list_screen, L"TRACK_INFO");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	fn_set_ui_object_clear[obj->type](obj, 1);
	obj = get_ui_object(net_game_list_screen, L"LAPS_INFO");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	y += y_size;
	game_list_lines[1] = get_screen_height(main_screen) * y;
	fn_set_ui_object_clear[obj->type](obj, 1);
	obj = get_ui_object(net_game_list_screen, L"VEHICLE_CLASS_INFO");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	fn_set_ui_object_clear[obj->type](obj, 1);
	obj = get_ui_object(net_game_list_screen, L"COLLISIONS_INFO");
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	fn_set_ui_object_clear[obj->type](obj, 1);
	height = fn_get_ui_object_virtual_y[obj->type](obj) + fn_get_ui_object_virtual_y_size[obj->type](obj) - top;
	obj = get_ui_object(net_game_list_screen, L"INFO_BAR_BG");
	fn_set_ui_object_clear[obj->type](obj, 0);
	fn_set_ui_object_virtual_y[obj->type](obj, top);
	fn_set_ui_object_virtual_y_size[obj->type](obj, height);
}

// FUNCTION: 0x4cea60
void set_net_game_list_positions(void)
{
	int i;
	int line = 2;
	float y;
	float y_size;
	float top;
	float height;
	wchar_t id[64];
	UI_OBJECT *background;

	for (i = 0; i < NUM_GAMES; i++)
	{
		safe_swprintf(id, 64, L"MATCH_INFO_%d", i + 1);
		game_list_info[i] = get_ui_object(net_game_list_screen, id);
		y_size = fn_get_ui_object_virtual_y_size[game_list_info[i]->type](game_list_info[i]);
		if (i != 0)
		{
			if (line < NUM_LINES)
			{
				y += y_size;
				game_list_lines[line++] = get_screen_height(main_screen) * y;
			}
		}
		else
			y = fn_get_ui_object_virtual_y_end[game_list_info[i]->type](game_list_info[i]);
		fn_set_ui_object_virtual_y[game_list_info[i]->type](game_list_info[i], y);
		fn_set_ui_object_colour[game_list_info[i]->type](game_list_info[i], 255, 0, 0, 255);
	}
	background = get_ui_object(net_game_list_screen, L"MATCH_INFO_BG");
	fn_set_ui_object_clear[background->type](background, 1);
	fn_set_ui_object_clear[background->type](background, 0);
	top = fn_get_ui_object_virtual_y[game_list_info[0]->type](game_list_info[0]);
	fn_set_ui_object_virtual_y[background->type](background, top);
	height = fn_get_ui_object_virtual_y[game_list_info[NUM_GAMES - 1]->type](game_list_info[NUM_GAMES - 1]) +
		fn_get_ui_object_virtual_y_size[game_list_info[NUM_GAMES - 1]->type](game_list_info[NUM_GAMES - 1]) - top;
	fn_set_ui_object_virtual_y_size[background->type](background, height);
}

// FUNCTION: 0x4cebf0
void initialise_net_game_list_bar(void)
{
	UI_OBJECT *bar = get_ui_object(net_game_list_screen, L"BAR_PULSE");
	UI_OBJECT *icon;
	void *graphic;

	fn_set_ui_object_colour_t_value_increment_type[bar->type](bar, 2);
	fn_set_ui_object_colour_time_length[bar->type](bar, 0.266667f);
	fn_set_ui_object_time_colour_function[bar->type](bar, menubar_pulse_function);
	icon = get_ui_object(bar, L"SELECT_ICON");
	graphic = get_enter_graphic();
	fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
}

// FUNCTION: 0x4cec60
void reset_net_game_list_bar(void)
{
	UI_OBJECT *bar = get_ui_object(net_game_list_screen, L"BAR_PULSE");

	fn_set_ui_object_colour_t_value_increment_type[bar->type](bar, 2);
	fn_set_ui_object_colour_time_length[bar->type](bar, 0.266667f);
	fn_set_ui_object_time_colour_function[bar->type](bar, menubar_pulse_function);
}

// FUNCTION: 0x4cecb0
void update_net_game_list(void)
{
	NETWORK_SESSION_SEARCH *search = get_network_race_search();
	NETWORK_SESSION *session;
	int i;
	int number;

	if (search)
	{
		number = get_network_session_search_number_of_sessions(search);
		if (number > NUM_GAMES)
			number = NUM_GAMES;
		for (i = 0; i < NUM_GAMES; i++)
			clear_net_game_list_game(game_list_info[i]);
		session = get_network_session_search_first_session(search);
		for (i = 0; i < number; i++)
		{
			set_net_game_list_game(i, session);
			session = get_network_session_search_next_session(search, session);
		}
	}
	else
		for (i = 0; i < NUM_GAMES; i++)
			fn_set_ui_object_item_number[game_list_info[i]->type](game_list_info[i], 0);
}

// FUNCTION: 0x4ced40
void set_net_game_list_game(int i, NETWORK_SESSION *session)
{
	UI_OBJECT *info = game_list_info[i];
	UI_OBJECT *obj;
	wchar_t text[64];
	int maximum;
	int number;

	obj = get_ui_object(info, L"HOST_NAME");
	fn_set_ui_object_text[obj->type](obj, get_network_session_name(session));
	obj = get_ui_object(info, L"PLAYER_NUMBERS");
	maximum = get_network_session_maximum_players(session);
	number = get_network_session_number_of_players(session);
	safe_swprintf(text, 64, L"%d / %d", number, maximum);
	fn_set_ui_object_text[obj->type](obj, text);
	fn_set_ui_object_item_number[info->type](info, (int)session);
}

// FUNCTION: 0x4cede0
void move_net_game_list_selection(int direction)
{
	int previous = game_list_selection;

	if (direction == 4)
	{
		if (game_list_selection > 0)
			game_list_selection--;
		else
			game_list_selection = NUM_GAMES - 1;
	}
	if (direction == 1)
	{
		if (game_list_selection < NUM_GAMES - 1)
			game_list_selection++;
		else
			game_list_selection = 0;
	}
	if (!fn_get_ui_object_item_number[game_list_info[game_list_selection]->type](game_list_info[game_list_selection]))
		game_list_selection = previous;
	update_net_game_list_info(game_list_info[game_list_selection]);
	set_net_game_list_colours(game_list_info[game_list_selection], 1);
	set_net_game_list_colours(fn_get_ui_object_up_connection[game_list_info[game_list_selection]->type](
		game_list_info[game_list_selection]), 0);
	set_net_game_list_colours(fn_get_ui_object_down_connection[game_list_info[game_list_selection]->type](
		game_list_info[game_list_selection]), 0);
	set_net_game_list_bar_position();
}

// FUNCTION: 0x4ceed0
void set_net_game_list_colours(UI_OBJECT *obj, int selected)
{
	RGB_COLOUR *text_colour;
	RGB_COLOUR *colour;
	UI_OBJECT *text;

	if (selected)
	{
		colour = &game_list_selected_background_colour;
		text_colour = &game_list_selected_text_colour;
	}
	else
	{
		colour = &game_list_normal_background_colour;
		text_colour = &game_list_normal_text_colour;
	}
	fn_set_ui_object_colour[obj->type](obj, colour->r, colour->g, colour->b, colour->a);
	text = get_ui_object(obj, L"HOST_NAME");
	fn_set_ui_object_font_colour[text->type](text, text_colour->r, text_colour->g, text_colour->b, text_colour->a);
	text = get_ui_object(obj, L"PLAYER_NUMBERS");
	fn_set_ui_object_font_colour[text->type](text, text_colour->r, text_colour->g, text_colour->b, text_colour->a);
}

// FUNCTION: 0x4cef80
void update_net_game_list_info(UI_OBJECT *obj)
{
	NETWORK_SESSION *session = (NETWORK_SESSION *)fn_get_ui_object_item_number[obj->type](obj);
	UI_OBJECT *info;
	LINKED_LIST_ELEMENT *track;
	int status;
	wchar_t text[256];
	wchar_t collisions[32];

	if (!session)
		return;
	info = get_ui_object(net_game_list_screen, L"STATUS_INFO");
	if (get_network_session_criteria(session, 9))
		status = (int)get_text(0x3f2);
	else
		status = (int)get_text(0x3f1);
	safe_swprintf(text, 256, L"%s: %s", get_text(0x3eb), status);
	fn_set_ui_object_text[info->type](info, text);
	info = get_ui_object(net_game_list_screen, L"TRACK_INFO");
	track = get_linked_list_element_from_id(get_track_database(), get_network_session_criteria(session, 0));
	safe_swprintf(text, 256, L"%s: %s", get_text(0x1d5), get_text(((DATABASE_TRACK *)(track + 1))->text_enum));
	fn_set_ui_object_text[info->type](info, text);
	info = get_ui_object(net_game_list_screen, L"LAPS_INFO");
	safe_swprintf(text, 256, L"%s: %d", get_text(0x195), get_network_session_criteria(session, 4));
	fn_set_ui_object_text[info->type](info, text);
	info = get_ui_object(net_game_list_screen, L"VEHICLE_CLASS_INFO");
	safe_swprintf(text, 256, L"%s: %s", get_text(0x1d1), get_text(car_group_info[get_network_session_criteria(session, 1)].car_group_enum));
	fn_set_ui_object_text[info->type](info, text);
	info = get_ui_object(net_game_list_screen, L"COLLISIONS_INFO");
	safe_swprintf(collisions, 32, L"%s", get_text(get_network_session_criteria(session, 3) ? 0x2ba : 0x2b8));
	safe_swprintf(text, 256, L"%s: %s", get_text(0x379), collisions);
	fn_set_ui_object_text[info->type](info, text);
}

// FUNCTION: 0x4cf1c0
void clear_net_game_list_game(UI_OBJECT *obj)
{
	UI_OBJECT *text;

	fn_set_ui_object_item_number[obj->type](obj, 0);
	text = get_ui_object(obj, L"HOST_NAME");
	fn_set_ui_object_text[text->type](text, L"");
	text = get_ui_object(obj, L"PLAYER_NUMBERS");
	fn_set_ui_object_text[text->type](text, L"");
}

// FUNCTION: 0x4cf210
void set_net_game_list_bar_position(void)
{
	UI_OBJECT *obj = game_list_info[game_list_selection];
	UI_OBJECT *bar = get_ui_object(net_game_list_screen, L"BAR_PULSE");
	float y = fn_get_ui_object_virtual_y[obj->type](obj) - 0.008333f;

	fn_set_ui_object_virtual_y[bar->type](bar, y);
}
