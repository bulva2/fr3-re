/* \fr3\source\ui\ui_scrns\ui_ntsea.c: an older network search screen (UI\NTSEA.UI) that nothing opens any more: track, car type,
   rating and collisions to search for, changed with the arrows. File name from its error messages; names are ours, after FR2's
   screen files. Original range 0x4bb8b0-0x4bbffc. */

#include <debug.h>
#include <safestr.h>
#include <gamepool.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <network.h>
#include <ui_init.h>

#define NUM_SEARCH_OPTIONS 6
#define SEARCH_OPTION_TRACK_TYPE 1
#define SEARCH_OPTION_CAR_TYPE 2
#define SEARCH_OPTION_RATING 3
#define SEARCH_OPTION_COLLISION 4
#define SEARCH_OPTION_START 5

#define NUM_SEARCH_CAR_TYPES 6

extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void set_network_race_search(NETWORK_SESSION_SEARCH *search);
extern void destroy_network_race_search(void);
extern void initialise_screen(UI_OBJECT *obj, int text, int a, int b);
extern void set_ui_object_in_sync_with_button(UI_OBJECT *value, UI_OBJECT *button);
extern void reposition_arrows_around_text(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void activate_a_popup_box(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void deactivate_a_popup_box(void);
extern void a_message_box_without_ok_button(wchar_t *text);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_track_database(void);

void net_search_options_screen_notify_function(UI_OBJECT *obj, int arg);
void net_search_options_update(void);
void net_search_options_highlighted_function(UI_OBJECT *obj, int arg);
void net_search_options_select_function(UI_OBJECT *obj, int arg);
void net_search_options_draw_function(UI_OBJECT *obj, int arg);
void net_search_options_error_function(UI_OBJECT *obj, int arg);

wchar_t *net_search_options_names[NUM_SEARCH_OPTIONS] = {L"Invalid", L"TRACKTYPE", L"CARTYPE", L"RATING", L"COLLISION",
	L"START"};
int net_search_options_state = 0;							/* 1 choosing, 2 searching, 3 finished */
UI_OBJECT *net_search_options_screen = 0;
LINKED_LIST *net_search_options_car_database = 0;
LINKED_LIST *net_search_options_track_database = 0;
int net_search_options_car_type = 0;
LINKED_LIST_ELEMENT *net_search_options_track = 0;
int net_search_options_rating = 0;
int net_search_options_collision = 1;
int net_search_options_result;
NETWORK_SESSION_SEARCH *net_search_options_search;
UI_OBJECT *net_search_options_right_arrow[NUM_SEARCH_OPTIONS];
UI_OBJECT *net_search_options_left_arrow[NUM_SEARCH_OPTIONS];
UI_OBJECT *net_search_options_value[NUM_SEARCH_OPTIONS];
UI_OBJECT *net_search_options_button[NUM_SEARCH_OPTIONS];

// FUNCTION: 0x4bb8b0
void initialise_ui_net_search_options_screens(void)
{
	int i;
	wchar_t text[32];

	net_search_options_screen = get_screen_ui_object(L"UI\\NTSEA.UI");
	fn_set_ui_object_notify_on[net_search_options_screen->type](net_search_options_screen, 3);
	fn_set_ui_object_function[net_search_options_screen->type](net_search_options_screen, net_search_options_screen_notify_function);
	fn_set_ui_object_draw_function[net_search_options_screen->type](net_search_options_screen, net_search_options_draw_function);
	for (i = 1; i < NUM_SEARCH_OPTIONS; i++)
	{
		net_search_options_button[i] = get_ui_object(net_search_options_screen, net_search_options_names[i]);
		safe_swprintf(text, 32, L"%s%s", net_search_options_names[i], L"NUMBER");
		net_search_options_value[i] = get_ui_object(net_search_options_screen, text);
		safe_swprintf(text, 32, L"%s%s", net_search_options_names[i], L"LEFTARROW");
		net_search_options_left_arrow[i] = get_ui_object(net_search_options_screen, text);
		safe_swprintf(text, 32, L"%s%s", net_search_options_names[i], L"RIGHTARROW");
		net_search_options_right_arrow[i] = get_ui_object(net_search_options_screen, text);
		if (net_search_options_button[i])
		{
			fn_set_ui_object_item_number[net_search_options_button[i]->type](net_search_options_button[i], i);
			fn_set_ui_object_function[net_search_options_button[i]->type](net_search_options_button[i],
				net_search_options_select_function);
			fn_set_ui_object_highlighted_function[net_search_options_button[i]->type](net_search_options_button[i],
				net_search_options_highlighted_function);
			fn_set_ui_object_text_enum[net_search_options_button[i]->type](net_search_options_button[i], 0);
			fn_set_ui_object_text[net_search_options_button[i]->type](net_search_options_button[i], net_search_options_names[i]);
		}
	}
	net_search_options_track_database = get_track_database();
	net_search_options_track = 0;
	net_search_options_car_database = get_car_database();
	net_search_options_car_type = 0;
	net_search_options_rating = 0;
	net_search_options_collision = 1;
}

// FUNCTION: 0x4bba70
void net_search_options_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	get_ui_object(net_search_options_screen, L"MOVINGWINDOW");
	set_ui_selected_object(net_search_options_button[SEARCH_OPTION_TRACK_TYPE]);
	initialise_screen(obj, 0x1b8, 0, 1);
	net_search_options_update();
	net_search_options_state = 1;
	destroy_network_race_search();
}

// FUNCTION: 0x4bbad0
UI_OBJECT *get_ui_net_search_options_screen(void)
{
	return net_search_options_screen;
}

// FUNCTION: 0x4bbaf0
void net_search_options_update(void)
{
	int i;

	for (i = 1; i < NUM_SEARCH_OPTIONS; i++)
	{
		switch (i)
		{
			case SEARCH_OPTION_TRACK_TYPE:
				if (net_search_options_track)
				{
					DATABASE_TRACK *track = (DATABASE_TRACK *)(net_search_options_track + 1);

					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], track->text_enum);
				}
				else
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2a7);
				break;
			case SEARCH_OPTION_CAR_TYPE:
				if (net_search_options_car_type > 0)
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i],
						car_group_info[net_search_options_car_type].car_group_enum);
				else
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2a7);
				break;
			case SEARCH_OPTION_RATING:
				if (net_search_options_rating == 0)
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2a6);
				else if (net_search_options_rating < 0)
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2a8);
				else if (net_search_options_rating > 0)
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2a9);
				break;
			case SEARCH_OPTION_COLLISION:
				if (net_search_options_collision)
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2ba);
				else
					fn_set_ui_object_text_enum[net_search_options_value[i]->type](net_search_options_value[i], 0x2b8);
				break;
			case SEARCH_OPTION_START:
				break;
			case 0:
			default:
#line 297 "\fr3\source\ui\ui_scrns\ui_ntsea.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled button id");
				break;
		}

		set_ui_object_in_sync_with_button(net_search_options_right_arrow[i], net_search_options_button[i]);
		set_ui_object_in_sync_with_button(net_search_options_left_arrow[i], net_search_options_button[i]);
		set_ui_object_in_sync_with_button(net_search_options_value[i], net_search_options_button[i]);
		reposition_arrows_around_text(net_search_options_value[i], net_search_options_left_arrow[i], net_search_options_right_arrow[i]);
	}
}

// FUNCTION: 0x4bbcb0
void net_search_options_highlighted_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	if (arg)
	{
		int *direction = (int *)arg;			/* 2 left, 3 right */

		if (*direction == 3 || *direction == 2)
		{
			switch (item)
			{
				case SEARCH_OPTION_TRACK_TYPE:
					if (*direction == 3)
					{
						if (!net_search_options_track)
							net_search_options_track = net_search_options_track_database->first_element;
						else
							net_search_options_track = net_search_options_track->next;
					}
					else if (*direction == 2)
					{
						if (!net_search_options_track)
							net_search_options_track = get_linked_list_last_element(net_search_options_track_database);
						else
							net_search_options_track = net_search_options_track->prev;
					}
					play_application_2d_sound_effect(8);
					break;
				case SEARCH_OPTION_CAR_TYPE:
					if (*direction == 3)
					{
						net_search_options_car_type++;
						if (net_search_options_car_type >= NUM_SEARCH_CAR_TYPES)
							net_search_options_car_type = 0;
					}
					else if (*direction == 2)
					{
						net_search_options_car_type--;
						if (net_search_options_car_type < 0)
							net_search_options_car_type = NUM_SEARCH_CAR_TYPES - 1;
					}
					play_application_2d_sound_effect(8);
					break;
				case SEARCH_OPTION_RATING:
					if (*direction == 3)
					{
						net_search_options_rating++;
						if (net_search_options_rating > 1)
							net_search_options_rating = -1;
					}
					else if (*direction == 2)
					{
						net_search_options_rating--;
						if (net_search_options_rating < -1)
							net_search_options_rating = 1;
					}
					play_application_2d_sound_effect(8);
					break;
				case SEARCH_OPTION_COLLISION:
					net_search_options_collision = !net_search_options_collision;
					play_application_2d_sound_effect(8);
					break;
				case SEARCH_OPTION_START:
					break;
				case 0:
				default:
#line 452 "\fr3\source\ui\ui_scrns\ui_ntsea.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button id %d", item);
					break;
			}
		}
	}
	net_search_options_update();
}

// FUNCTION: 0x4bbe70
void net_search_options_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	if (fn_get_ui_object_item_number[obj->type](obj) == SEARCH_OPTION_START)
	{
		net_search_options_search = create_network_session_search(get_game_memory_pool(0x17));
		set_network_session_search_criteria(net_search_options_search, 0, net_search_options_track ?
			*(unsigned char *)&((DATABASE_TRACK *)(net_search_options_track + 1))->track_id : -1);
		set_network_session_search_criteria(net_search_options_search, 1, !net_search_options_car_type ? -1 : net_search_options_car_type);
		set_network_session_search_criteria(net_search_options_search, 2, net_search_options_rating);
		set_network_session_search_criteria(net_search_options_search, 3, net_search_options_collision);
		net_search_options_result = 0;
		start_network_session_search(net_search_options_search);
		net_search_options_state = 2;
		a_message_box_without_ok_button(L"SEARCHING FOR SESSIONS");
	}
}

// FUNCTION: 0x4bbf50
void net_search_options_draw_function(UI_OBJECT *obj, int arg)
{
	if (net_search_options_state == 2)
	{
		if (get_network_session_search_state(net_search_options_search) == 5)
		{
			deactivate_a_popup_box();
			net_search_options_result = get_network_session_search_number_of_sessions(net_search_options_search);
			net_search_options_state = 3;
			if (net_search_options_result)
			{
				set_game_flow_ui_module_state(2);
				set_network_race_search(net_search_options_search);
			}
			else
				activate_a_popup_box(get_text(0x402), 0, net_search_options_error_function, 1);
		}
	}
}

// FUNCTION: 0x4bbfd0
void net_search_options_error_function(UI_OBJECT *obj, int arg)
{
	fn_get_ui_object_item_number[obj->type](obj);
	deactivate_a_popup_box();
	destroy_network_session_search(get_game_memory_pool(0x17), net_search_options_search);
	set_game_flow_ui_module_state(1);
}
