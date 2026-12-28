/* ui_ntgms.c (named after its screen, UI\NTGMS.UI): the list of network games found, five at a time with arrows to scroll, and the
   track, car type and players of the highlighted one. Names are ours, after FR2's screen files. Original range 0x4ba200-0x4ba78e. */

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
#include <ui_funcs.h>

extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void set_network_race_session(NETWORK_SESSION *session);
extern void join_network_race_session(int a);
extern void start_network_race(void);
extern NETWORK_SESSION *get_network_session_search_first_session(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION *get_network_session_search_next_session(NETWORK_SESSION_SEARCH *search, NETWORK_SESSION *session);
extern int get_network_session_criteria(NETWORK_SESSION *session, int index);
extern wchar_t *get_network_session_name(NETWORK_SESSION *session);
extern void set_ui_selected_object(UI_OBJECT *obj);
extern LINKED_LIST *get_track_database(void);
extern RGB_COLOUR ui_text_colour;

#define NUM_NET_GAMES_BUTTONS 5
#define NET_GAMES_TEXT_LENGTH 64

void net_games_update_arrows(void);
void net_games_screen_notify_function(UI_OBJECT *obj, int arg);
void net_games_screen_draw_function(UI_OBJECT *obj, int arg);
void net_games_button_highlighted_function(UI_OBJECT *obj, int arg);
void net_games_select_function(UI_OBJECT *obj, int arg);
void net_games_update_list(void);

int net_games_selected_button = 0;
UI_OBJECT *net_games_screen = 0;
NETWORK_SESSION_SEARCH *net_games_search;
UI_OBJECT *net_games_arrow_down;
UI_OBJECT *net_games_up_arrow;
int net_games_first_session;						/* the one on the first button */
int net_games_count;
NETWORK_SESSION *net_games_session;					/* the highlighted one */
UI_OBJECT *net_games_button[NUM_NET_GAMES_BUTTONS];
UI_OBJECT *net_games_info;

// FUNCTION: 0x4ba200
void initialise_ui_net_games_screens(void)
{
	wchar_t text[32];
	int loop;

	net_games_selected_button = 0;
	net_games_screen = get_screen_ui_object(L"UI\\NTGMS.UI");
	fn_set_ui_object_function[net_games_screen->type](net_games_screen, net_games_screen_notify_function);
	fn_set_ui_object_notify_on[net_games_screen->type](net_games_screen, 3);
	fn_set_ui_object_draw_function[net_games_screen->type](net_games_screen, net_games_screen_draw_function);
	net_games_up_arrow = get_ui_object(net_games_screen, L"UPARROW");
	net_games_arrow_down = get_ui_object(net_games_screen, L"DOWNARROW");
	net_games_info = get_ui_object(net_games_screen, L"SERVERINFO");
	for (loop = 0; loop < NUM_NET_GAMES_BUTTONS; loop++)
	{
		safe_swprintf(text, 32, L"BUTTON%d", loop + 1);
		net_games_button[loop] = get_ui_object(net_games_screen, text);
		if (net_games_button[loop])
		{
			fn_set_ui_object_item_number[net_games_button[loop]->type](net_games_button[loop], loop);
			fn_set_ui_object_function[net_games_button[loop]->type](net_games_button[loop], net_games_select_function);
			fn_set_ui_object_highlighted_function[net_games_button[loop]->type](net_games_button[loop],
				net_games_button_highlighted_function);
		}
	}
	net_games_first_session = 0;
}

// FUNCTION: 0x4ba320
void net_games_update_arrows(void)
{
	set_ui_selected_object(net_games_button[net_games_selected_button]);
	if (net_games_count > NUM_NET_GAMES_BUTTONS && net_games_first_session + NUM_NET_GAMES_BUTTONS < net_games_count)
		fn_set_ui_object_drawable[net_games_arrow_down->type](net_games_arrow_down, 1);
	else
		fn_set_ui_object_drawable[net_games_arrow_down->type](net_games_arrow_down, 0);
	if (net_games_first_session > 0)
		fn_set_ui_object_drawable[net_games_up_arrow->type](net_games_up_arrow, 1);
	else
		fn_set_ui_object_drawable[net_games_up_arrow->type](net_games_up_arrow, 0);
}

// FUNCTION: 0x4ba3a0
void net_games_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	net_games_search = get_network_race_search();
	if (!net_games_search)
	{
		set_game_flow_ui_module_state(1);
		return;
	}
	net_games_count = get_network_session_search_number_of_sessions(net_games_search);
	net_games_first_session = 0;
	net_games_update_list();
	fn_set_ui_object_drawable[net_games_up_arrow->type](net_games_up_arrow, 0);
	fn_set_ui_object_drawable[net_games_arrow_down->type](net_games_arrow_down, 0);
	set_ui_selected_object(net_games_button[0]);
	set_ui_object_in_sync_with_button(net_games_up_arrow, net_games_button[0]);
	set_ui_object_in_sync_with_button(net_games_arrow_down, net_games_button[0]);
	initialise_screen(obj, 0x393, 1, 1);
	net_games_update_arrows();
}

// FUNCTION: 0x4ba450
UI_OBJECT *get_ui_net_games_screen(void)
{
	return net_games_screen;
}

// FUNCTION: 0x4ba460
void net_games_screen_draw_function(UI_OBJECT *obj, int arg)
{
	net_games_update_list();
}

// FUNCTION: 0x4ba470
void net_games_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int loop;

	fn_get_ui_object_item_number[obj->type](obj);
	for (loop = 0; loop < NUM_NET_GAMES_BUTTONS; loop++)
	{
		if (obj == net_games_button[loop])
			net_games_selected_button = loop;
	}
	if (arg)
	{
		int *direction = (int *)arg;

		if (*direction == 4)
		{
			if (net_games_first_session > 0)
			{
				net_games_first_session--;
				net_games_update_arrows();
			}
		}
		else if (*direction == 1)
		{
			if (net_games_first_session + NUM_NET_GAMES_BUTTONS < net_games_count)
			{
				net_games_first_session++;
				net_games_update_arrows();
			}
		}
	}
}

// FUNCTION: 0x4ba500
void net_games_select_function(UI_OBJECT *obj, int arg)
{
	set_network_race_session(net_games_session);
	join_network_race_session(0);
	start_network_race();
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4ba520
void net_games_update_list(void)
{
	wchar_t text[NET_GAMES_TEXT_LENGTH];
	NETWORK_SESSION *session;
	int loop;
	int count = net_games_first_session;

	net_games_search = get_network_race_search();
	if (!net_games_search)
		return;
	session = get_network_session_search_first_session(net_games_search);
	while (count > 0)
	{
		session = get_network_session_search_next_session(net_games_search, session);
		count--;
	}
	for (loop = 0; loop < NUM_NET_GAMES_BUTTONS; loop++)
	{
		if (loop + net_games_first_session < net_games_count)
		{
			fn_set_ui_object_font_type[net_games_button[loop]->type](net_games_button[loop], 2);
			fn_set_ui_object_highlighted_font_type[net_games_button[loop]->type](net_games_button[loop], 2);
			safe_swprintf(text, NET_GAMES_TEXT_LENGTH, L"%d: %s", loop + net_games_first_session + 1, get_network_session_name(session));
			fn_set_ui_object_text[net_games_button[loop]->type](net_games_button[loop], text);
			fn_set_ui_object_drawable[net_games_button[loop]->type](net_games_button[loop], 1);
			if (loop == net_games_selected_button)
			{
				LINKED_LIST *tracks;
				DATABASE_TRACK *track;
				int car_group;

				ui_object_destroy_list_items(net_games_info);
				ui_object_destroy_list_items(net_games_info);
				tracks = get_track_database();
				track = (DATABASE_TRACK *)(get_linked_list_element_from_id(tracks, get_network_session_criteria(session, 0)) + 1);
				car_group = get_network_session_criteria(session, 1);
				safe_swprintf(text, NET_GAMES_TEXT_LENGTH, L"%s: %s", get_text(0x1d5), get_text(track->text_enum));
				add_to_pop_up_list(text, net_games_info, 0, 0, 2, ui_text_colour);
				safe_swprintf(text, NET_GAMES_TEXT_LENGTH, L"%s: %s", get_text(0x1d1), get_text(car_group_info[car_group].car_group_enum));
				add_to_pop_up_list(text, net_games_info, 0, 0, 2, ui_text_colour);
				safe_swprintf(text, NET_GAMES_TEXT_LENGTH, L"%s: %d    %s %d", get_text(0x157), get_network_session_criteria(session, 2),
					get_text(0x379), get_network_session_criteria(session, 3));
				add_to_pop_up_list(text, net_games_info, 0, 0, 2, ui_text_colour);
				net_games_session = session;
			}
			session = get_network_session_search_next_session(net_games_search, session);
		}
		else
			fn_set_ui_object_drawable[net_games_button[loop]->type](net_games_button[loop], 0);
	}
}
