/* \fr3\source\ui\ui_scrns\ui_multi.c: the multiplayer menu (UI\MULTI.UI), two buttons with a menu bar that slides to
   the highlighted one; the network button goes away when there is no network. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <as_spch.h>
#include <network.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_msgbx.h>

extern int get_driver_profile_item_used_before(int type);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);

void multi_screen_notify_function(UI_OBJECT *obj, int arg);
void multi_button_highlighted_function(UI_OBJECT *obj, int arg);
void multi_select_function(UI_OBJECT *obj, int arg);
void multi_screen_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *multi_menu_bar = 0;
UI_OBJECT *multi_screen = 0;
int multi_current_button = -1;
int multi_selected_option = -1;
UI_OBJECT *multi_network_button;
UI_OBJECT *multi_split_screen_button;

// FUNCTION: 0x4b8b10
void initialise_ui_multi_screens(void)
{
	multi_current_button = 3;
	multi_screen = get_screen_ui_object(L"UI\\MULTI.UI");
	fn_set_ui_object_notify_on[multi_screen->type](multi_screen, 3);
	fn_set_ui_object_function[multi_screen->type](multi_screen, multi_screen_notify_function);
	fn_set_ui_object_draw_function[multi_screen->type](multi_screen, multi_screen_draw_function);
	multi_menu_bar = get_ui_object(multi_screen, L"MENUBAR");
	multi_split_screen_button = get_ui_object(multi_screen, L"BUTTON1");
	fn_set_ui_object_item_number[multi_split_screen_button->type](multi_split_screen_button, 3);
	fn_set_ui_object_function[multi_split_screen_button->type](multi_split_screen_button, multi_select_function);
	fn_set_ui_object_highlighted_function[multi_split_screen_button->type](multi_split_screen_button,
		multi_button_highlighted_function);
	multi_network_button = get_ui_object(multi_screen, L"BUTTON2");
	fn_set_ui_object_item_number[multi_network_button->type](multi_network_button, 6);
	fn_set_ui_object_function[multi_network_button->type](multi_network_button, multi_select_function);
	fn_set_ui_object_highlighted_function[multi_network_button->type](multi_network_button, multi_button_highlighted_function);
	fn_set_ui_object_text_enum[multi_network_button->type](multi_network_button, 0xc3);
	if (!func_430200())
	{
		fn_set_ui_object_drawable[multi_network_button->type](multi_network_button, 0);
		fn_set_ui_object_disabled[multi_network_button->type](multi_network_button, 1);
	}
}

// FUNCTION: 0x4b8c50
void multi_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		multi_selected_option = -1;
		if (multi_current_button == 3)
			set_ui_selected_object(multi_split_screen_button);
		else
			set_ui_selected_object(multi_network_button);
		func_4a2980(obj, 0x1aa, 1, 1);
	}
	else if (is_a_popup_active())
		deactivate_a_popup_box();
}

// FUNCTION: 0x4b8cc0
UI_OBJECT *get_ui_multi_screen(void)
{
	return multi_screen;
}

// FUNCTION: 0x4b8cd0
void multi_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg)
		return;
	multi_current_button = fn_get_ui_object_item_number[obj->type](obj);
	fn_set_ui_object_x_start[multi_menu_bar->type](multi_menu_bar, fn_get_ui_object_x_end[multi_menu_bar->type](multi_menu_bar));
	fn_set_ui_object_y_start[multi_menu_bar->type](multi_menu_bar, fn_get_ui_object_y_end[multi_menu_bar->type](multi_menu_bar));
	fn_set_ui_object_x_end[multi_menu_bar->type](multi_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[multi_menu_bar->type](multi_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(multi_menu_bar);
}

// FUNCTION: 0x4b8d90
void multi_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x1b, type);
	func_4a36b0(multi_screen);
	switch (type)
	{
		case 6:
			play_application_direct_speech(0xbc);
			break;
		case 3:
			if (get_driver_profile_item_used_before(4))
				play_application_direct_speech(0xc5);
			break;
		default:
#line 199 "\fr3\source\ui\ui_scrns\ui_multi.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Illegal gameflow type %d!", type);
			break;
	}
}

// FUNCTION: 0x4b8e10
void multi_screen_draw_function(UI_OBJECT *obj, int arg)
{
}
