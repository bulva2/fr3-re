/* \fr3\source\ui\ui_scrns\ui_servr.c: the server address screen (UI\SERVR.UI): a text box typed into with the Windows
   character handler, and a connect button that starts a session search for that address. Names are ours. */

#include <string.h>
#include <windows.h>
#include <gamepool.h>
#include <inputsys.h>
#include <network.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <wstring.h>
#include <ui_init.h>
#include <ui_funcs.h>

extern void disable_events(void);
extern NETWORK_SESSION_SEARCH *create_network_session_search(MEMORY_POOL pool);
extern void destroy_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void reset_network_session_search(MEMORY_POOL pool, NETWORK_SESSION_SEARCH *search);
extern void set_network_race_search(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION_SEARCH *get_network_race_search(void);
extern void set_next_ui_module(int module);
extern void initialise_text_box(UI_OBJECT *obj);
extern void delete_text_box_character(UI_OBJECT *obj);
extern void add_text_to_text_box(UI_OBJECT *obj, wchar_t *text);
extern void get_text_box_text(UI_OBJECT *obj, char *text);

void servr_screen_notify_function(UI_OBJECT *obj, int arg);
void servr_button_highlighted_function(UI_OBJECT *obj, int arg);
void servr_select_function(UI_OBJECT *obj, int arg);
void servr_text_box_function(UI_OBJECT *obj, int arg);
void servr_blank_function(void);
LRESULT servr_character_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

UI_OBJECT *servr_screen = 0;
UI_OBJECT *servr_text_box = 0;
UI_OBJECT *servr_highlighted = 0;
int servr_editing = 0;
UI_OBJECT *servr_server_address_text_box;
UI_OBJECT *servr_server_address_button;
UI_OBJECT *servr_connect_button;

// FUNCTION: 0x4d1390
void initialise_ui_servr_screens(void)
{
	servr_screen = get_screen_ui_object(L"UI\\SERVR.UI");
	fn_set_ui_object_function[servr_screen->type](servr_screen, servr_screen_notify_function);
	servr_server_address_text_box = get_ui_object(servr_screen, L"SERVER_ADDRESS_TEXTBOX");
	fn_set_ui_object_function[servr_server_address_text_box->type](servr_server_address_text_box, servr_text_box_function);
	servr_server_address_button = get_ui_object(servr_screen, L"SERVER_ADDRESS_BUTTON");
	fn_set_ui_object_highlighted_function[servr_server_address_button->type](servr_server_address_button, servr_button_highlighted_function);
	fn_set_ui_object_function[servr_server_address_button->type](servr_server_address_button, servr_select_function);
	servr_connect_button = get_ui_object(servr_screen, L"CONNECT_BUTTON");
	fn_set_ui_object_highlighted_function[servr_connect_button->type](servr_connect_button, servr_button_highlighted_function);
	fn_set_ui_object_function[servr_connect_button->type](servr_connect_button, servr_select_function);
	initialise_text_box(servr_server_address_text_box);
}

// FUNCTION: 0x4d1450
UI_OBJECT *get_ui_servr_screen(void)
{
	return servr_screen;
}

// FUNCTION: 0x4d1460
void servr_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		if (!servr_highlighted)
			servr_highlighted = servr_server_address_button;
		set_ui_selected_object(servr_highlighted);
		initialise_screen(servr_screen, 0x477, 1, 1);
		set_ui_selected_object(servr_highlighted);
		servr_editing = 0;
	}
}

// FUNCTION: 0x4d14c0
void servr_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	move_menubar(servr_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4d14e0
void servr_select_function(UI_OBJECT *obj, int arg)
{
	char address[256];

	servr_highlighted = obj;
	if (obj == servr_server_address_button)
	{
		servr_text_box = servr_server_address_text_box;
		set_ui_selected_object(servr_server_address_text_box);
		servr_editing = 1;
		set_back_event_function_ptr(servr_blank_function);
		add_character_handler(servr_character_handler);
	}
	else if (obj == servr_connect_button)
	{
		NETWORK_SESSION_SEARCH *search;

		servr_editing = 0;
		servr_text_box = 0;
		get_text_box_text(servr_server_address_text_box, address);
		if (!strlen(address))
		{
			reset_ui_object(obj);
			return;
		}
		search = get_network_race_search();
		if (search)
		{
			reset_network_session_search(get_game_memory_pool(0x46), search);
			destroy_network_session_search(get_game_memory_pool(0x46), search);
		}
		search = create_network_session_search(get_game_memory_pool(0x46));
		search->use_address_name = 1;
		safe_strcpy(search->address_name, 0x100, address);
		set_network_race_search(search);
		set_next_ui_module(0x25);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4d1600
void servr_text_box_function(UI_OBJECT *obj, int arg)
{
	set_ui_selected_object(servr_highlighted);
	remove_character_handler();
	servr_editing = 0;
	disable_events();
	set_back_event_function_ptr(0);
}

// FUNCTION: 0x4d1630
void servr_blank_function(void)
{
}

// FUNCTION: 0x4d1640
LRESULT servr_character_handler(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	wchar_t text[2];
	char character[2];

	if (servr_text_box && servr_editing == 1)
	{
		switch (wparam)
		{
			case 8:
				delete_text_box_character(servr_text_box);
				break;
			case 0xd:
			case 0x1b:
				break;
			default:
				character[0] = wparam;
				character[1] = 0;
				char_to_wchar(text, character);
				add_text_to_text_box(servr_text_box, text);
				break;
		}
	}
	return 0;
}
