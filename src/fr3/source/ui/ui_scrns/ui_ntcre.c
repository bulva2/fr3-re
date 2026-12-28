/* \fr3\source\ui\ui_scrns\ui_ntcre.c: the screen for creating a network game (UI\NTCRE.UI), also used to change a session's settings and
   to search for one: car type, track, collision, laps and slots. File name from its error messages; names are ours, after FR2's
   screen files. Original range 0x4b8e20-0x4ba1fd. */

#include <debug.h>
#include <safestr.h>
#include <wstring.h>
#include <linklist.h>
#include <gametype.h>
#include <gamepool.h>
#include <db_track.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <snd_init.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <netgame.h>
#include <network.h>

#define MAXIMUM_NET_SLOTS 6
#define MAXIMUM_NET_LAPS 9
#define NUM_CAR_GROUPS 6

enum NET_CREATE_BUTTONS
{
	NET_CREATE_INVALID,
	NET_CREATE_CAR_TYPE,
	NET_CREATE_TRACK_TYPE,
	NET_CREATE_COLLISION,
	NET_CREATE_LAPS,
	NET_CREATE_PUBLIC_SLOTS,
	NET_CREATE_PRIVATE_SLOTS,
	NET_CREATE_START,
	NUM_NET_CREATE_BUTTONS
};

enum NET_CREATE_STATES
{
	NET_CREATE_STATE_INVALID,
	NET_CREATE_STATE_IDLE,
	NET_CREATE_STATE_STARTING,
	NET_CREATE_STATE_SEARCHING,
	NET_CREATE_STATE_SEARCHED
};

extern char *get_network_player_name_setting(void);										/* the computer's name */
extern int host_network_session(NETWORK_SESSION *session);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern void set_network_session_criteria(NETWORK_SESSION *session, int index, int value);
extern void set_network_session_open_slots(NETWORK_SESSION *session, int value);
extern void set_network_session_open_private_slots(NETWORK_SESSION *session, int value);
extern void set_network_session_name(NETWORK_SESSION *session, const wchar_t *name);
extern NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern void start_network_race(void);
extern void set_network_race_session(NETWORK_SESSION *session);
extern NETWORK_SESSION *get_network_race_session(void);
extern void set_network_race_search(NETWORK_SESSION_SEARCH *search);
extern void destroy_network_race_search(void);
extern void join_network_race_session(int a);
extern void host_network_race_session(void);
extern int get_gameflow_current_ui_module_type(void);
extern int get_ui_error_screen_drawable(void);
extern void initialise_screen(UI_OBJECT *obj, int text, int a, int b);
extern void set_ui_object_in_sync_with_button(UI_OBJECT *value, UI_OBJECT *button);
extern void reposition_arrows_around_text(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void activate_a_popup_box(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void deactivate_a_popup_box(void);
extern void a_message_box_without_ok_button(wchar_t *text);
extern int is_a_popup_active(void);
extern void activate_a_loading_box(wchar_t *text);
extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern LINKED_LIST *get_car_database(void);

void net_create_screen_notify_function(UI_OBJECT *obj, int arg);
void net_create_update_buttons(void);
void net_create_button_highlighted_function(UI_OBJECT *obj, int arg);
void net_create_next_track(void);
void net_create_previous_track(void);
void net_create_next_car_group(void);
void net_create_previous_car_group(void);
void net_create_select_function(UI_OBJECT *obj, int arg);
void net_create_screen_draw_function(UI_OBJECT *obj, int arg);
void net_create_no_games_function(UI_OBJECT *obj, int arg);
void net_create_update_values(void);

wchar_t *net_create_button_names[NUM_NET_CREATE_BUTTONS] = {L"Invalid", L"CARTYPE", L"TRACKTYPE", L"COLLISION", L"LAPS",
	L"PUBLICSLOTS", L"PRIVATESLOTS", L"START"};
int net_create_finished = 0;
int net_create_no_games = 0;
int net_create_cancelled = 0;
int net_create_laps = 3;
int net_create_public_slots = 6;
int net_create_private_slots = 0;
int net_create_collision = 1;
int net_create_game_type = 0;
int net_create_state = NET_CREATE_STATE_INVALID;
UI_OBJECT *net_create_menu_bar = 0;
UI_OBJECT *net_create_screen = 0;
int net_create_module = 0;
LINKED_LIST *net_create_car_database = 0;
LINKED_LIST *net_create_track_database = 0;
int net_create_car_group = 3;
LINKED_LIST_ELEMENT *net_create_track = 0;

UI_OBJECT *net_create_button[NUM_NET_CREATE_BUTTONS];
NETWORK_SESSION *net_create_session;
UI_OBJECT *net_create_arrow_right;
UI_OBJECT *net_create_arrow_left;
int net_create_count;
UI_OBJECT *net_create_value[NUM_NET_CREATE_BUTTONS];
int net_create_role;
NETWORK_SESSION_SEARCH *net_create_search;

extern LINKED_LIST *get_track_database(void);

// FUNCTION: 0x4b8e20
void initialise_ui_net_create_screens(void)
{
	wchar_t text[32];
	int i;

	net_create_public_slots = MAXIMUM_NET_SLOTS;
	net_create_private_slots = 0;
	net_create_screen = get_screen_ui_object(L"UI\\NTCRE.UI");
	fn_set_ui_object_notify_on[net_create_screen->type](net_create_screen, 3);
	fn_set_ui_object_function[net_create_screen->type](net_create_screen, net_create_screen_notify_function);
	fn_set_ui_object_draw_function[net_create_screen->type](net_create_screen, net_create_screen_draw_function);
	net_create_menu_bar = get_ui_object(net_create_screen, L"MENUBAR");
	net_create_arrow_left = get_ui_object(net_create_screen, L"LEFTARROW");
	net_create_arrow_right = get_ui_object(net_create_screen, L"RIGHTARROW");
	for (i = 1; i < NUM_NET_CREATE_BUTTONS; i++)
	{
		net_create_button[i] = get_ui_object(net_create_screen, net_create_button_names[i]);
		safe_swprintf(text, 32, L"%s%s", net_create_button_names[i], L"NUMBER");
		net_create_value[i] = get_ui_object(net_create_screen, text);
		if (net_create_button[i])
		{
			fn_set_ui_object_item_number[net_create_button[i]->type](net_create_button[i], i);
			fn_set_ui_object_function[net_create_button[i]->type](net_create_button[i], net_create_select_function);
			fn_set_ui_object_highlighted_function[net_create_button[i]->type](net_create_button[i],
				net_create_button_highlighted_function);
		}
	}
	net_create_track_database = get_track_database();
	net_create_track = net_create_track_database->first_element;
	net_create_car_database = get_car_database();
	fn_set_ui_object_drawable[net_create_button[NET_CREATE_COLLISION]->type](net_create_button[NET_CREATE_COLLISION], 1);
	fn_set_ui_object_drawable[net_create_value[NET_CREATE_COLLISION]->type](net_create_value[NET_CREATE_COLLISION], 1);
}

// FUNCTION: 0x4b8fd0
void net_create_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int text = 0x390;
		int i;
		int graphic;

		get_ui_object(net_create_screen, L"MOVINGWINDOW");
		net_create_state = NET_CREATE_STATE_IDLE;
		fn_set_ui_object_drawable[net_create_button[NET_CREATE_PUBLIC_SLOTS]->type](net_create_button[NET_CREATE_PUBLIC_SLOTS], 0);
		fn_set_ui_object_drawable[net_create_button[NET_CREATE_PRIVATE_SLOTS]->type](net_create_button[NET_CREATE_PRIVATE_SLOTS], 0);
		fn_set_ui_object_drawable[net_create_value[NET_CREATE_PUBLIC_SLOTS]->type](net_create_value[NET_CREATE_PUBLIC_SLOTS], 0);
		fn_set_ui_object_drawable[net_create_value[NET_CREATE_PRIVATE_SLOTS]->type](net_create_value[NET_CREATE_PRIVATE_SLOTS], 0);
		net_create_module = get_gameflow_current_ui_module_type();
		switch (net_create_module)
		{
			case UI_MODULE_NET_CREATE:
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_PUBLIC_SLOTS]->type](net_create_button[NET_CREATE_PUBLIC_SLOTS], 1);
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_PRIVATE_SLOTS]->type](net_create_button[NET_CREATE_PRIVATE_SLOTS], 1);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_PUBLIC_SLOTS]->type](net_create_value[NET_CREATE_PUBLIC_SLOTS], 1);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_PRIVATE_SLOTS]->type](net_create_value[NET_CREATE_PRIVATE_SLOTS], 1);
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_PUBLIC_SLOTS]->type](net_create_button[NET_CREATE_PUBLIC_SLOTS], 0);
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_PRIVATE_SLOTS]->type](net_create_button[NET_CREATE_PRIVATE_SLOTS], 0);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_PUBLIC_SLOTS]->type](net_create_value[NET_CREATE_PUBLIC_SLOTS], 0);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_PRIVATE_SLOTS]->type](net_create_value[NET_CREATE_PRIVATE_SLOTS], 0);
				if (!net_create_track)
					net_create_track = net_create_track_database->first_element;
				if (net_create_car_group <= 0 || net_create_car_group >= NUM_CAR_GROUPS)
					net_create_car_group = 3;
				if (net_create_laps < 1 || net_create_laps > MAXIMUM_NET_LAPS)
					net_create_laps = 3;
				break;
			case UI_MODULE_NET_ALTER_SETTINGS:
				net_create_session = get_network_race_session();
				if (net_create_session)
				{
					net_create_track = get_linked_list_element_from_id(get_track_database(), get_network_session_criteria(net_create_session, 0));
					net_create_car_group = get_network_session_criteria(net_create_session, 1);
					net_create_game_type = get_network_session_criteria(net_create_session, 2);
					net_create_collision = get_network_session_criteria(net_create_session, 3);
					net_create_laps = get_network_session_criteria(net_create_session, 4);
				}
				break;
		}

		destroy_network_race_search();
		switch (net_create_module)
		{
			case UI_MODULE_NET_QUICK_MATCH:
				set_ui_selected_object(net_create_button[NET_CREATE_START]);
				net_create_select_function(net_create_button[NET_CREATE_START], 0);
				break;
			case UI_MODULE_NET_SEARCH:
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_COLLISION]->type](net_create_button[NET_CREATE_COLLISION], 1);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_COLLISION]->type](net_create_value[NET_CREATE_COLLISION], 1);
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_LAPS]->type](net_create_button[NET_CREATE_LAPS], 0);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_LAPS]->type](net_create_value[NET_CREATE_LAPS], 0);
				fn_set_ui_object_virtual_y_start[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0.54209f);
				fn_set_ui_object_virtual_y_end[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0.54209f);
				graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\NET\\NTSEA.PSD");
				fn_set_ui_object_texture_graphic_enum[net_create_screen->type](net_create_screen, graphic);
				fn_set_ui_object_text_enum[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0x377);
				text = 0x390;
				break;
			case UI_MODULE_NET_ALTER_SETTINGS:
			case UI_MODULE_NET_CREATE:
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_LAPS]->type](net_create_button[NET_CREATE_LAPS], 1);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_LAPS]->type](net_create_value[NET_CREATE_LAPS], 1);
				fn_set_ui_object_drawable[net_create_button[NET_CREATE_COLLISION]->type](net_create_button[NET_CREATE_COLLISION], 1);
				fn_set_ui_object_drawable[net_create_value[NET_CREATE_COLLISION]->type](net_create_value[NET_CREATE_COLLISION], 1);
				fn_set_ui_object_virtual_y_start[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0.683757f);
				fn_set_ui_object_virtual_y_end[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0.683757f);
				graphic = get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\NET\\NTCRE.PSD");
				fn_set_ui_object_texture_graphic_enum[net_create_screen->type](net_create_screen, graphic);
				if (net_create_module == UI_MODULE_NET_CREATE)
				{
					fn_set_ui_object_text_enum[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0x376);
					text = 0x391;
				}
				else
				{
					fn_set_ui_object_text_enum[net_create_button[NET_CREATE_START]->type](net_create_button[NET_CREATE_START], 0x2a6);
					text = 0x391;
				}
				break;
			default:
#line 498 "\fr3\source\ui\ui_scrns\ui_ntcre.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("UI module is not in a valid state for entering this screen %d (%s)", net_create_module,
					ui_module_type_names[net_create_module]);
				break;
		}

		net_create_role = get_network_connection_type();
		for (i = 1; i < NUM_NET_CREATE_BUTTONS; i++)
		{
			if (net_create_role == 2)
				fn_set_ui_object_disabled[net_create_button[i]->type](net_create_button[i], 1);
			else
				fn_set_ui_object_disabled[net_create_button[i]->type](net_create_button[i], 0);
		}
		if (net_create_module == UI_MODULE_NET_CREATE)
		{
			set_ui_selected_object(net_create_button[NET_CREATE_START]);
			initialise_screen(obj, text, 0, 1);
			set_ui_selected_object(net_create_button[NET_CREATE_START]);
		}
		else
		{
			set_ui_selected_object(net_create_button[NET_CREATE_CAR_TYPE]);
			initialise_screen(obj, text, 0, 1);
			set_ui_selected_object(net_create_button[NET_CREATE_CAR_TYPE]);
		}
	}
	else if (is_a_popup_active())
		deactivate_a_popup_box();
}

// FUNCTION: 0x4b9450
UI_OBJECT *get_ui_net_create_screen(void)
{
	return net_create_screen;
}

// FUNCTION: 0x4b9460
void net_create_update_buttons(void)
{
	int i;

	net_create_update_values();
	for (i = 1; i < NUM_NET_CREATE_BUTTONS; i++)
	{
		set_ui_object_in_sync_with_button(net_create_value[i], net_create_button[i]);
		if (get_ui_selected_object() == net_create_button[i])
		{
			float x = fn_get_ui_object_x_end[net_create_arrow_right->type](net_create_arrow_right);

			reposition_arrows_around_text(net_create_value[i], net_create_arrow_left, net_create_arrow_right);
			fn_set_ui_object_x_start[net_create_arrow_right->type](net_create_arrow_right, x);
		}
	}
}

// FUNCTION: 0x4b9510
void net_create_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);
	UI_OBJECT *icons;
	UI_OBJECT *icon;
	float offset;
	float icon_x;
	float x;

	if (arg)
	{
		int *direction = (int *)arg;

		if (*direction == 3 || *direction == 2)
		{
			switch (button_id)
			{
				case NET_CREATE_TRACK_TYPE:
					if (*direction == 3)
						net_create_next_track();
					else if (*direction == 2)
						net_create_previous_track();
					play_application_2d_sound_effect(8);
					break;
				case NET_CREATE_CAR_TYPE:
					if (*direction == 3)
						net_create_next_car_group();
					else if (*direction == 2)
						net_create_previous_car_group();
					play_application_2d_sound_effect(8);
					break;
				case NET_CREATE_COLLISION:
					net_create_collision = net_create_collision == 0;
					play_application_2d_sound_effect(8);
					break;
				case NET_CREATE_PUBLIC_SLOTS:
					if (*direction == 3)
					{
						net_create_public_slots++;
						if (net_create_public_slots > MAXIMUM_NET_SLOTS)
							net_create_public_slots = MAXIMUM_NET_SLOTS;
						if (MAXIMUM_NET_SLOTS - net_create_public_slots < net_create_private_slots)
							net_create_private_slots--;
					}
					else if (*direction == 2)
					{
						net_create_public_slots--;
						if (net_create_public_slots < 2)
						{
							net_create_public_slots = 1;
							net_create_private_slots = net_create_private_slots < 1 ? 1 : net_create_private_slots;
						}
					}
					play_application_2d_sound_effect(8);
					break;
				case NET_CREATE_PRIVATE_SLOTS:
					if (*direction == 3)
					{
						net_create_private_slots++;
						if (net_create_private_slots > MAXIMUM_NET_SLOTS - 1)
							net_create_private_slots = MAXIMUM_NET_SLOTS - 1;
						if (MAXIMUM_NET_SLOTS - net_create_private_slots < net_create_public_slots)
							net_create_public_slots--;
					}
					else if (*direction == 2)
					{
						net_create_private_slots--;
						if (net_create_private_slots < 0)
							net_create_private_slots = 0;
						if (net_create_public_slots == 1)
							net_create_private_slots = net_create_private_slots < 1 ? 1 : net_create_private_slots;
					}
					play_application_2d_sound_effect(8);
					break;
				case NET_CREATE_LAPS:
					if (*direction == 3)
					{
						if (net_create_laps < MAXIMUM_NET_LAPS)
							net_create_laps++;
					}
					else if (*direction == 2)
					{
						if (net_create_laps > 1)
							net_create_laps--;
					}
					break;
				case NET_CREATE_START:
					break;
				case NET_CREATE_INVALID:
				default:
#line 757 "\fr3\source\ui\ui_scrns\ui_ntcre.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button id %d", button_id);
					break;
			}
		}
	}
	net_create_update_buttons();
	icons = get_ui_object(net_create_screen, L"MENUBAR_ICONS");
	icon = get_ui_object(net_create_screen, L"MENUBAR_ICON");
	icon_x = fn_get_ui_object_virtual_x[icon->type](icon);
	offset = (fn_get_ui_object_virtual_y_size[net_create_menu_bar->type](net_create_menu_bar) -
		fn_get_ui_object_virtual_y_size[net_create_arrow_left->type](net_create_arrow_left)) * 0.5f;
	fn_set_ui_object_x_start[net_create_menu_bar->type](net_create_menu_bar,
		fn_get_ui_object_x_end[net_create_menu_bar->type](net_create_menu_bar));
	fn_set_ui_object_y_start[net_create_menu_bar->type](net_create_menu_bar,
		fn_get_ui_object_y_end[net_create_menu_bar->type](net_create_menu_bar));
	fn_set_ui_object_y_start[net_create_arrow_left->type](net_create_arrow_left,
		fn_get_ui_object_y_end[net_create_menu_bar->type](net_create_menu_bar) + offset);
	fn_set_ui_object_y_start[net_create_arrow_right->type](net_create_arrow_right,
		fn_get_ui_object_y_end[net_create_menu_bar->type](net_create_menu_bar) + offset);
	if (obj == net_create_button[NET_CREATE_START])
	{
		x = fn_get_ui_object_x_end[obj->type](obj);
		fn_set_ui_object_drawable[net_create_arrow_left->type](net_create_arrow_left, 0);
		fn_set_ui_object_drawable[net_create_arrow_right->type](net_create_arrow_right, 0);
		fn_set_ui_object_drawable[icons->type](icons, 1);
		fn_set_ui_object_virtual_x[net_create_arrow_right->type](net_create_arrow_right,
			fn_get_ui_object_virtual_x[net_create_arrow_left->type](net_create_arrow_left));
	}
	else
	{
		x = fn_get_ui_object_x_end[net_create_arrow_right->type](net_create_arrow_right) +
			fn_get_ui_object_x_size_end[net_create_arrow_right->type](net_create_arrow_right) - 1.0f;
		fn_set_ui_object_drawable[net_create_arrow_left->type](net_create_arrow_left, 1);
		fn_set_ui_object_drawable[net_create_arrow_right->type](net_create_arrow_right, 1);
		fn_set_ui_object_drawable[icons->type](icons, 0);
	}
	fn_set_ui_object_x_end[net_create_menu_bar->type](net_create_menu_bar, x + icon_x);
	fn_set_ui_object_y_end[net_create_menu_bar->type](net_create_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	fn_set_ui_object_y_end[net_create_arrow_left->type](net_create_arrow_left, fn_get_ui_object_y_end[obj->type](obj) + offset);
	fn_set_ui_object_y_end[net_create_arrow_right->type](net_create_arrow_right, fn_get_ui_object_y_end[obj->type](obj) + offset);
	reset_position_time_values(net_create_menu_bar);
	reset_position_time_values(net_create_arrow_left);
	reset_position_time_values(net_create_arrow_right);
}

// FUNCTION: 0x4b9a10
void net_create_next_track(void)
{
	DATABASE_TRACK *track;

	do
	{
		net_create_track = net_create_track->next;
		if (!net_create_track)
			net_create_track = net_create_track_database->first_element;
		track = (DATABASE_TRACK *)((unsigned int)net_create_track + sizeof(LINKED_LIST_ELEMENT));
	} while (!check_car_group_valid_track(net_create_car_group, track->track_group_type));
}

// FUNCTION: 0x4b9a50
void net_create_previous_track(void)
{
	DATABASE_TRACK *track;

	do
	{
		net_create_track = net_create_track->prev;
		if (!net_create_track)
			net_create_track = get_linked_list_last_element(net_create_track_database);
		track = (DATABASE_TRACK *)((unsigned int)net_create_track + sizeof(LINKED_LIST_ELEMENT));
	} while (!check_car_group_valid_track(net_create_car_group, track->track_group_type));
}

// FUNCTION: 0x4b9aa0
void net_create_next_car_group(void)
{
	net_create_car_group++;
	if (net_create_car_group >= NUM_CAR_GROUPS)
		net_create_car_group = 1;
	if (!check_car_group_valid_track(net_create_car_group, ((DATABASE_TRACK *)(net_create_track + 1))->track_group_type))
		net_create_next_track();
}

// FUNCTION: 0x4b9ae0
void net_create_previous_car_group(void)
{
	net_create_car_group--;
	if (net_create_car_group <= 0)
		net_create_car_group = NUM_CAR_GROUPS - 1;
	if (!check_car_group_valid_track(net_create_car_group, ((DATABASE_TRACK *)(net_create_track + 1))->track_group_type))
		net_create_next_track();
}

// FUNCTION: 0x4b9b40
void net_create_select_function(UI_OBJECT *obj, int arg)
{
	wchar_t name[256];

	reset_ui_object(obj);
	if (fn_get_ui_object_item_number[obj->type](obj) != NET_CREATE_START)
	{
		set_ui_selected_object(net_create_button[NET_CREATE_START]);
		return;
	}
	if (fn_get_ui_object_item_number[obj->type](obj) == NET_CREATE_START)
	{
		DATABASE_TRACK *track;
		int track_id;
		int car_group;

		if (net_create_track)
		{
			track = (DATABASE_TRACK *)(net_create_track + 1);
			track_id = track->track_id;
		}
		else
			track_id = -1;
		if (!net_create_car_group)
			car_group = -1;
		else
			car_group = net_create_car_group;
		if (!check_car_group_valid_track(car_group, track->track_group_type))
			ui_select_sound_effect = 9;
		else
		{
			switch (net_create_module)
			{
				case UI_MODULE_NET_CREATE:
					net_create_session = create_network_session();
					set_network_session_open_slots(net_create_session, net_create_public_slots);
					set_network_session_open_private_slots(net_create_session, net_create_private_slots);
					set_network_session_criteria(net_create_session, 0, track_id);
					set_network_session_criteria(net_create_session, 1, car_group);
					set_network_session_criteria(net_create_session, 2, -1);
					set_network_session_criteria(net_create_session, 3, net_create_collision);
					set_network_session_criteria(net_create_session, 4, net_create_laps);
					set_network_session_criteria(net_create_session, 5, 0);
					set_network_session_criteria(net_create_session, 6, 0);
					set_network_session_criteria(net_create_session, 7, 0);
					set_network_session_criteria(net_create_session, 8, 0);
					set_network_session_criteria(net_create_session, 9, 0);
					set_network_session_name(net_create_session, L"FR3 Session");
					char_to_wchar(name, get_network_player_name_setting());
					set_network_session_name(net_create_session, name);
					set_network_race_session(net_create_session);
					host_network_race_session();
					if (!host_network_session(net_create_session))
					{
#line 1107 "\fr3\source\ui\ui_scrns\ui_ntcre.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Unable to start network server session");
					}
					start_network_race();
					add_ui_data_item_int(get_ui_data_output_ptr(), 0x2b, 0);
					net_create_state = NET_CREATE_STATE_STARTING;
					net_create_finished = 0;
					net_create_no_games = 0;
					net_create_cancelled = 0;
					activate_a_loading_box(get_text(0x3dc));
					ui_select_sound_effect = 1;
					break;
				case UI_MODULE_NET_QUICK_MATCH:
				case UI_MODULE_NET_SEARCH:
					net_create_search = create_network_session_search(get_game_memory_pool(0x17));
					net_create_count = 0;
					start_network_session_search(net_create_search);
					net_create_state = NET_CREATE_STATE_SEARCHING;
					net_create_finished = 0;
					net_create_no_games = 0;
					net_create_cancelled = 0;
					a_message_box_without_ok_button(get_text(0x3dd));
					ui_select_sound_effect = 0;
					break;
				case UI_MODULE_NET_ALTER_SETTINGS:
					net_create_role = get_network_connection_type();
					if (net_create_role == 1)
					{
						int changed;

						net_create_session = get_network_race_session();
						changed = 0;
						if (get_network_session_criteria(net_create_session, 0) != track_id || get_network_session_criteria(net_create_session, 1) != car_group)
							changed = 1;
						set_network_session_criteria(net_create_session, 0, track_id);
						set_network_session_criteria(net_create_session, 1, car_group);
						set_network_session_criteria(net_create_session, 2, net_create_game_type);
						set_network_session_criteria(net_create_session, 3, net_create_collision);
						set_network_session_criteria(net_create_session, 4, net_create_laps);
						add_ui_data_item_int(get_ui_data_output_ptr(), 0x2b, changed);
					}
					set_game_flow_ui_module_state(2);
					ui_select_sound_effect = 1;
					break;
				default:
#line 1205 "\fr3\source\ui\ui_scrns\ui_ntcre.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unhandled ui module type %d (%s)", net_create_module, ui_module_type_names[net_create_module]);
					break;
			}
		}
	}
}

// FUNCTION: 0x4b9f00
void net_create_screen_draw_function(UI_OBJECT *obj, int arg)
{
	switch (net_create_state)
	{
		case NET_CREATE_STATE_STARTING:
			if (get_network_state() == 5)
			{
				net_create_finished = 1;
				net_create_state = NET_CREATE_STATE_IDLE;
			}
			break;
		case NET_CREATE_STATE_SEARCHING:
			if (get_network_session_search_state(net_create_search) == 5)
			{
				net_create_count = get_network_session_search_number_of_sessions(net_create_search);
				net_create_state = NET_CREATE_STATE_SEARCHED;
				if (net_create_count)
				{
					net_create_finished = 1;
					set_network_race_search(net_create_search);
					if (net_create_module == UI_MODULE_NET_QUICK_MATCH)
					{
						set_network_race_session(get_network_session_search_first_session(net_create_search));
						join_network_race_session(0);
						start_network_race();
					}
				}
				else
					net_create_no_games = 1;
			}
			break;
	}

	if (!get_ui_error_screen_drawable() && !net_create_cancelled)
	{
		if (net_create_finished)
		{
			set_game_flow_ui_module_state(2);
			net_create_finished = 0;
		}
		else if (net_create_no_games)
		{
			activate_a_popup_box(get_text(0x3df), 0, net_create_no_games_function, 1);
			net_create_no_games = 0;
		}
	}
}

// FUNCTION: 0x4ba020
void net_create_no_games_function(UI_OBJECT *obj, int arg)
{
	fn_get_ui_object_item_number[obj->type](obj);
	deactivate_a_popup_box();
	destroy_network_session_search(get_game_memory_pool(0x17), net_create_search);
	set_game_flow_ui_module_state(1);
}

// FUNCTION: 0x4ba070
void net_create_update_values(void)
{
	wchar_t text[32];
	int i;

	for (i = 1; i < NUM_NET_CREATE_BUTTONS; i++)
	{
		switch (i)
		{
			case NET_CREATE_TRACK_TYPE:
				if (net_create_track)
				{
					DATABASE_TRACK *track = (DATABASE_TRACK *)((unsigned int)net_create_track + sizeof(LINKED_LIST_ELEMENT));

					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i], track->text_enum);
				}
				else
					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i], 0x2a7);
				break;
			case NET_CREATE_CAR_TYPE:
				if (net_create_car_group > 0)
					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i],
						car_group_info[net_create_car_group].car_group_enum);
				else
					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i], 0x2a7);
				break;
			case NET_CREATE_COLLISION:
				if (net_create_collision)
					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i], 0x2ba);
				else
					fn_set_ui_object_text_enum[net_create_value[i]->type](net_create_value[i], 0x2b8);
				break;
			case NET_CREATE_PUBLIC_SLOTS:
				safe_swprintf(text, 32, L"%d", net_create_public_slots);
				fn_set_ui_object_text[net_create_value[i]->type](net_create_value[i], text);
				break;
			case NET_CREATE_PRIVATE_SLOTS:
				safe_swprintf(text, 32, L"%d", net_create_private_slots);
				fn_set_ui_object_text[net_create_value[i]->type](net_create_value[i], text);
				break;
			case NET_CREATE_LAPS:
				safe_swprintf(text, 32, L"%d", net_create_laps);
				fn_set_ui_object_text[net_create_value[i]->type](net_create_value[i], text);
				break;
			case NET_CREATE_START:
				break;
			case NET_CREATE_INVALID:
			default:
#line 1487 "\fr3\source\ui\ui_scrns\ui_ntcre.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled button id %d", i);
				break;
		}
	}
}
