/* \fr3\source\ui\ui_scrns\ui_ford.c: the Ford Racing menu (UI\FORD.UI), five buttons with a menu bar that slides to
   the highlighted one. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <as_spch.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

extern int func_49c630(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern int get_driver_profile_item_used_before(int type);

#define NUM_FORD_BUTTONS 6

void ford_screen_notify_function(UI_OBJECT *obj, int arg);
void ford_button_highlighted_function(UI_OBJECT *obj, int arg);
void ford_select_function(UI_OBJECT *obj, int arg);

UI_OBJECT *ford_menu_bar = 0;
UI_OBJECT *ford_screen = 0;
int ford_button_text[NUM_FORD_BUTTONS] = { 0, 0xc0, 0xb5, 0xb6, 0xb7, 0xbd };
UI_OBJECT *ford_buttons[NUM_FORD_BUTTONS];

// FUNCTION: 0x4b3c60
void initialise_ui_ford_screens(void)
{
	int i;
	wchar_t name[32];

	ford_screen = get_screen_ui_object(L"UI\\FORD.UI");
	fn_set_ui_object_function[ford_screen->type](ford_screen, ford_screen_notify_function);
	fn_set_ui_object_notify_on[ford_screen->type](ford_screen, 3);
	ford_menu_bar = get_ui_object(ford_screen, L"MENUBAR");
	for (i = 1; i < NUM_FORD_BUTTONS; i++)
	{
		safe_swprintf(name, 32, L"BUTTON%d", i);
		ford_buttons[i] = get_ui_object(ford_screen, name);
		if (ford_buttons[i])
		{
			fn_set_ui_object_item_number[ford_buttons[i]->type](ford_buttons[i], i);
			fn_set_ui_object_function[ford_buttons[i]->type](ford_buttons[i], ford_select_function);
			fn_set_ui_object_highlighted_function[ford_buttons[i]->type](ford_buttons[i], ford_button_highlighted_function);
			fn_set_ui_object_text_enum[ford_buttons[i]->type](ford_buttons[i], ford_button_text[i]);
		}
	}
}

// FUNCTION: 0x4b3d40
void ford_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int selected;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	selected = func_49c630();
	if (selected > 0 && selected < NUM_FORD_BUTTONS)
		set_ui_selected_object(ford_buttons[selected]);
	else
		set_ui_selected_object(ford_buttons[1]);
	func_4a2980(obj, 0x1bb, 1, 1);
}

// FUNCTION: 0x4b3d90
UI_OBJECT *get_ui_ford_screen(void)
{
	return ford_screen;
}

// FUNCTION: 0x4b3da0
void ford_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg)
		return;
	fn_set_ui_object_x_start[ford_menu_bar->type](ford_menu_bar, fn_get_ui_object_x_end[ford_menu_bar->type](ford_menu_bar));
	fn_set_ui_object_y_start[ford_menu_bar->type](ford_menu_bar, fn_get_ui_object_y_end[ford_menu_bar->type](ford_menu_bar));
	fn_set_ui_object_x_end[ford_menu_bar->type](ford_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[ford_menu_bar->type](ford_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(ford_menu_bar);
}

// FUNCTION: 0x4b3e60
void ford_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x1a, type);
	func_4a36b0(ford_screen);
	switch (type)
	{
		case 2:
			if (get_driver_profile_item_used_before(1))
				play_application_direct_speech(0x81);
			break;
		case 3:
			if (get_driver_profile_item_used_before(2))
				play_application_direct_speech(0x8a);
			break;
		case 1:
			if (get_driver_profile_item_used_before(3))
				play_application_direct_speech(0x9b);
			break;
		case 4:
			play_application_direct_speech(0xb5);
			break;
		case 5:
			break;
		default:
#line 248 "\fr3\source\ui\ui_scrns\ui_ford.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid mode type");
			break;
	}
}
