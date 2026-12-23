/* \fr3\source\ui\ui_scrns\ui_ntmen.c: the network menu (UI\NTMEN.UI): create a game, search for one or look for a quick match. File name
   from its error messages; names are ours, after FR2's screen files. Original range 0x4bb440-0x4bb8ab. */

#include <debug.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

#define NUM_NET_MENU_BUTTONS 4

/* the buttons' item numbers, passed on to the game flow */
#define NET_MENU_ITEM_CREATE 0x27
#define NET_MENU_ITEM_SEARCH 0x28
#define NET_MENU_ITEM_QUICK_MATCH 0x29

extern void func_49c230(int module);
extern char func_49ca80(void);
extern void func_49caa0(int value);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *obj, int text);
extern void func_4a4d20(void);
extern void func_4b80c0(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void func_4b8560(void);
extern int func_4b8810(void);

void net_menu_screen_notify_function(UI_OBJECT *obj, int arg);
void net_menu_button_highlighted_function(UI_OBJECT *obj, int arg);
void net_menu_select_function(UI_OBJECT *obj, int arg);
void net_menu_back_function(void);
void net_menu_message_function(UI_OBJECT *obj, int arg);

UI_OBJECT *net_menu_menu_bar = 0;
UI_OBJECT *net_menu_screen = 0;
int net_menu_current_button = 1;
int net_menu_reset_button = 0;
UI_OBJECT *net_menu_button[NUM_NET_MENU_BUTTONS];

// FUNCTION: 0x4bb440
void initialise_ui_net_menu_screens(void)
{
	int i;

	net_menu_current_button = 3;
	net_menu_screen = get_screen_ui_object(L"UI\\NTMEN.UI");
	fn_set_ui_object_function[net_menu_screen->type](net_menu_screen, net_menu_screen_notify_function);
	fn_set_ui_object_notify_on[net_menu_screen->type](net_menu_screen, 3);
	net_menu_button[1] = get_ui_object(net_menu_screen, L"BUTTON1");
	net_menu_button[2] = get_ui_object(net_menu_screen, L"BUTTON2");
	net_menu_button[3] = get_ui_object(net_menu_screen, L"BUTTON3");
	net_menu_menu_bar = get_ui_object(net_menu_screen, L"MENUBAR");
	for (i = 1; i < NUM_NET_MENU_BUTTONS; i++)
	{
		if (net_menu_button[i])
		{
			fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0);
			switch (i)
			{
				case 0:
					break;
				case 3:
					fn_set_ui_object_item_number[net_menu_button[i]->type](net_menu_button[i], NET_MENU_ITEM_CREATE);
					fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0x376);
					break;
				case 2:
					fn_set_ui_object_item_number[net_menu_button[i]->type](net_menu_button[i], NET_MENU_ITEM_SEARCH);
					fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0x375);
					fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0x5b0);
					break;
				case 1:
					fn_set_ui_object_item_number[net_menu_button[i]->type](net_menu_button[i], NET_MENU_ITEM_QUICK_MATCH);
					fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0x374);
					fn_set_ui_object_text_enum[net_menu_button[i]->type](net_menu_button[i], 0x5af);
					break;
				default:
#line 132 "\fr3\source\ui\ui_scrns\ui_ntmen.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case in ui_ntmen");
					break;
			}
			fn_set_ui_object_drawable[net_menu_button[i]->type](net_menu_button[i], 1);
			fn_set_ui_object_function[net_menu_button[i]->type](net_menu_button[i], net_menu_select_function);
			fn_set_ui_object_highlighted_function[net_menu_button[i]->type](net_menu_button[i], net_menu_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4bb630
void net_menu_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		if (net_menu_reset_button)
		{
			net_menu_current_button = 3;
			set_ui_selected_object(net_menu_button[3]);
			net_menu_reset_button = 0;
		}
		else
			set_ui_selected_object(net_menu_button[net_menu_current_button]);
		func_4a2980(obj, 0xc3, 1, 1);
		set_back_event_function_ptr(net_menu_back_function);
		if (func_49ca80())
		{
			func_4b80c0(get_text(0x40f), 0, net_menu_message_function, 1);
			func_49caa0(0);
		}
	}
	else
	{
		if (func_4b8810())
			func_4b8560();
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4bb6f0
UI_OBJECT *get_ui_net_menu_screen(void)
{
	return net_menu_screen;
}

// FUNCTION: 0x4bb700
void net_menu_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int item;
	int i;

	if (arg)
		return;
	item = fn_get_ui_object_item_number[obj->type](obj);
	for (i = 0; i < NUM_NET_MENU_BUTTONS; i++)
	{
		if (obj == net_menu_button[i])
			net_menu_current_button = i;
	}
	fn_set_ui_object_x_start[net_menu_menu_bar->type](net_menu_menu_bar,
		fn_get_ui_object_x_end[net_menu_menu_bar->type](net_menu_menu_bar));
	fn_set_ui_object_y_start[net_menu_menu_bar->type](net_menu_menu_bar,
		fn_get_ui_object_y_end[net_menu_menu_bar->type](net_menu_menu_bar));
	fn_set_ui_object_x_end[net_menu_menu_bar->type](net_menu_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[net_menu_menu_bar->type](net_menu_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(net_menu_menu_bar);
	switch (item)
	{
		case NET_MENU_ITEM_CREATE:
			func_4a36a0(net_menu_screen, 0x640);
			break;
		case NET_MENU_ITEM_QUICK_MATCH:
			func_4a36a0(net_menu_screen, 0x641);
			break;
		case NET_MENU_ITEM_SEARCH:
			func_4a36a0(net_menu_screen, 0x63e);
			break;
		default:
#line 265 "\fr3\source\ui\ui_scrns\ui_ntmen.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled case in ui_ntmen");
			break;
	}
}

// FUNCTION: 0x4bb840
void net_menu_select_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), item, item);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4bb870
void net_menu_back_function(void)
{
	func_49c230(UI_MODULE_GAME_FLOW_MULTIPLAYER);
	set_back_event_function_ptr(0);
}

// FUNCTION: 0x4bb890
void net_menu_message_function(UI_OBJECT *obj, int arg)
{
	func_4b8560();
	func_4a4d20();
}

// FUNCTION: 0x4bb8a0
void reset_net_menu_current_button(void)
{
	net_menu_reset_button = 1;
}
