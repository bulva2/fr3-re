/* \fr3\source\ui\ui_scrns\ui_drdet.c: the driver details screen (UI\DRDET.UI): game summary, records and trophy cabinet.
   Names are FR2's; its static functions carry a driver_details_ prefix here (match.py keys names across files). */

#include <debug.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_scrns.h>
#include <ui_init.h>

#define NUM_DRIVER_DETAILS_BUTTONS 4

extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

void driver_details_screen_notify_function(UI_OBJECT *obj, int arg);
void driver_details_button_highlighted_function(UI_OBJECT *obj, int arg);
void driver_details_select_function(UI_OBJECT *obj, int arg);
void driver_details_initialise_buttons(void);
int driver_details_get_button_index(UI_OBJECT *obj);

UI_OBJECT *driver_details_screen = 0;
int driver_details_current_button = 0;
UI_OBJECT *driver_details_buttons[NUM_DRIVER_DETAILS_BUTTONS];

// FUNCTION: 0x4b2670
void initialise_ui_driver_details_screens(void)
{
	driver_details_screen = get_screen_ui_object(L"UI\\DRDET.UI");
	fn_set_ui_object_function[driver_details_screen->type](driver_details_screen, driver_details_screen_notify_function);
	fn_set_ui_object_notify_on[driver_details_screen->type](driver_details_screen, 3);
	driver_details_initialise_buttons();
}

// FUNCTION: 0x4b26b0
UI_OBJECT *get_ui_driver_details_screen(void)
{
	return driver_details_screen;
}

// FUNCTION: 0x4b26c0
void driver_details_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		if (driver_details_current_button == 0)
			driver_details_current_button = 1;
		set_ui_selected_object(driver_details_buttons[driver_details_current_button]);
		func_4a2980(obj, 0x1a0, 1, 1);
		set_ui_selected_object(driver_details_buttons[driver_details_current_button]);
	}
}

// FUNCTION: 0x4b2720
void driver_details_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	driver_details_current_button = driver_details_get_button_index(obj);
	func_4a3da0(driver_details_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4b2750
void driver_details_select_function(UI_OBJECT *obj, int arg)
{
	int option_type = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x16, option_type);
	func_4a36b0(driver_details_screen);
	switch (option_type)
	{
		case 1:
			play_application_direct_speech(0xc7);
			break;
		case 5:
			play_application_direct_speech(0xc8);
			break;
		case 4:
			play_application_direct_speech(0xc3);
			break;
		default:
#line 269 "\fr3\source\ui\ui_scrns\ui_drdet.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("illegal option_type %d", option_type);
			break;
	}
}

// FUNCTION: 0x4b27d0
void driver_details_initialise_buttons(void)
{
	int i;
	wchar_t *names[NUM_DRIVER_DETAILS_BUTTONS] = {L"BUTTON_INVALID", L"GAME_SUMMARY_BUTTON", L"RECORDS_BUTTON", L"TROPHY_CABINET_BUTTON"};
	int types[NUM_DRIVER_DETAILS_BUTTONS] = {0, 1, 4, 5};

	for (i = 1; i < NUM_DRIVER_DETAILS_BUTTONS; i++)
	{
		driver_details_buttons[i] = get_ui_object(driver_details_screen, names[i]);
		fn_set_ui_object_highlighted_function[driver_details_buttons[i]->type](driver_details_buttons[i], driver_details_button_highlighted_function);
		fn_set_ui_object_function[driver_details_buttons[i]->type](driver_details_buttons[i], driver_details_select_function);
		fn_set_ui_object_item_number[driver_details_buttons[i]->type](driver_details_buttons[i], types[i]);
	}
}

// FUNCTION: 0x4b2860
int driver_details_get_button_index(UI_OBJECT *obj)
{
	int i;
	int button_index = 0;

	for (i = 1; i < NUM_DRIVER_DETAILS_BUTTONS; i++)
	{
		if (obj == driver_details_buttons[i])
			button_index = i;
	}
	return button_index;
}
