/* \fr3\source\ui\ui_scrns\ui_drivr.c: the driver profile screen (UI\DRIVR.UI): continue, new or load a profile. Names are
   FR2's; its static functions carry a driver_profile_ prefix here (match.py keys names across files). */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_init.h>

extern int get_current_driver_profile_index(void);
extern wchar_t *get_driver_profile_name(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *obj, int text);

#define NUM_DRIVER_PROFILE_BUTTONS 4

void driver_profile_screen_notify_function(UI_OBJECT *obj, int arg);
void driver_profile_button_highlighted_function(UI_OBJECT *obj, int arg);
void driver_profile_select_function(UI_OBJECT *obj, int arg);

UI_OBJECT *driver_profile_screen = 0;
int driver_profile_current_button = 0;
UI_OBJECT *driver_profile_buttons[NUM_DRIVER_PROFILE_BUTTONS];

// FUNCTION: 0x4b2890
void initialise_ui_driver_profile_screens(void)
{
	int i;

	driver_profile_current_button = 2;
	driver_profile_screen = get_screen_ui_object(L"UI\\DRIVR.UI");
	fn_set_ui_object_function[driver_profile_screen->type](driver_profile_screen, driver_profile_screen_notify_function);
	fn_set_ui_object_notify_on[driver_profile_screen->type](driver_profile_screen, 3);
	driver_profile_buttons[1] = get_ui_object(driver_profile_screen, L"CONTINUE");
	driver_profile_buttons[2] = get_ui_object(driver_profile_screen, L"NEW");
	driver_profile_buttons[3] = get_ui_object(driver_profile_screen, L"LOAD");
	for (i = 1; i < NUM_DRIVER_PROFILE_BUTTONS; i++)
	{
		if (driver_profile_buttons[i])
		{
			switch (i)
			{
				case 1:
					fn_set_ui_object_item_number[driver_profile_buttons[i]->type](driver_profile_buttons[i], 1);
					break;
				case 2:
					fn_set_ui_object_item_number[driver_profile_buttons[i]->type](driver_profile_buttons[i], 2);
					break;
				case 3:
					fn_set_ui_object_item_number[driver_profile_buttons[i]->type](driver_profile_buttons[i], 3);
					break;
				default:
#line 87 "\fr3\source\ui\ui_scrns\ui_drivr.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case to set item number: %d", i);
					break;
			}
			fn_set_ui_object_function[driver_profile_buttons[i]->type](driver_profile_buttons[i], driver_profile_select_function);
			fn_set_ui_object_highlighted_function[driver_profile_buttons[i]->type](driver_profile_buttons[i],
				driver_profile_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4b29b0
void driver_profile_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int driver_index;
	wchar_t text[64];

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	driver_index = get_current_driver_profile_index();
	if (driver_index >= 0)
	{
		safe_swprintf(text, 64, L"%s", get_text_with_name(0x152, get_driver_profile_name()));
		fn_set_ui_object_text[driver_profile_buttons[1]->type](driver_profile_buttons[1], text);
		fn_set_ui_object_font_colour[driver_profile_buttons[1]->type](driver_profile_buttons[1], ui_text_colour.r, ui_text_colour.g,
			ui_text_colour.b, ui_text_colour.a);
		fn_set_ui_object_disabled[driver_profile_buttons[1]->type](driver_profile_buttons[1], 0);
		fn_set_ui_object_drawable[driver_profile_buttons[1]->type](driver_profile_buttons[1], 1);
		set_ui_selected_object(driver_profile_buttons[driver_profile_current_button]);
	}
	else
	{
		fn_set_ui_object_text[driver_profile_buttons[1]->type](driver_profile_buttons[1], get_text(0x240));
		fn_set_ui_object_font_colour[driver_profile_buttons[1]->type](driver_profile_buttons[1], ui_disabled_colour.r, ui_disabled_colour.g,
			ui_disabled_colour.b, ui_disabled_colour.a);
		fn_set_ui_object_disabled[driver_profile_buttons[1]->type](driver_profile_buttons[1], 1);
		fn_set_ui_object_drawable[driver_profile_buttons[1]->type](driver_profile_buttons[1], 0);
		set_ui_selected_object(driver_profile_buttons[2]);
	}
	fn_set_ui_object_drawable[driver_profile_buttons[1]->type](driver_profile_buttons[1], 0);
	func_4a2980(obj, 0x1a5, 1, 0);
}

// FUNCTION: 0x4b2b30
UI_OBJECT *get_ui_driver_profile_screen(void)
{
	return driver_profile_screen;
}

// FUNCTION: 0x4b2b40
void driver_profile_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int selected_id;
	int i;

	if (arg)
		return;
	selected_id = fn_get_ui_object_item_number[obj->type](obj);
	for (i = 0; i < NUM_DRIVER_PROFILE_BUTTONS; i++)
	{
		if (obj == driver_profile_buttons[i])
			driver_profile_current_button = i;
	}
	switch (selected_id)
	{
		case 1:
			func_4a36a0(driver_profile_screen, 0x14a);
			break;
		case 2:
			func_4a36a0(driver_profile_screen, 0x64b);
			break;
		case 3:
			func_4a36a0(driver_profile_screen, 0x64a);
			break;
		default:
#line 209 "\fr3\source\ui\ui_scrns\ui_drivr.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled case in ui_options");
			break;
	}
}

// FUNCTION: 0x4b2be0
void driver_profile_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x18, type);
	set_game_flow_ui_module_state(2);
}
