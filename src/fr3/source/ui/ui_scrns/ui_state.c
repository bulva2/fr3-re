/* \fr3\source\ui\ui_scrns\ui_state.c (name ours, after UI\STATE.UI): the driver's statistics screen. FR3 fills the rows with
   fixed 2/2 values. Function names are ours, after FR2's screen files. */

#include <safestr.h>
#include <rgb.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_scrns.h>

extern int get_current_driver_profile_index(void);
extern wchar_t *func_4a0fb0(int profile);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *screen, int text);
extern void func_4a5980(UI_OBJECT *obj);
extern int data_5918ac;
extern int data_590d20;
extern RGB_COLOUR data_8d9f88;

void state_screen_notify_function(UI_OBJECT *obj, int arg);
void state_button_select_function(UI_OBJECT *obj, int arg);
void state_screen_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *state_screen = 0;
int state_number_of_rows = 0;

// FUNCTION: 0x4c3880
void initialise_ui_state_screens(void)
{
	state_screen = get_screen_ui_object(L"UI\\STATE.UI");
	fn_set_ui_object_function[state_screen->type](state_screen, state_screen_notify_function);
	fn_set_ui_object_draw_function[state_screen->type](state_screen, state_screen_draw_function);
	fn_set_ui_object_notify_on[state_screen->type](state_screen, 3);
}

// FUNCTION: 0x4c38d0
void state_screen_notify_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *names;
	UI_OBJECT *values = get_ui_object(state_screen, L"LISTBOX2");

	names = get_ui_object(state_screen, L"LISTBOX1");
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *button;
		UI_OBJECT *driver_name;
		UI_OBJECT *rating;
		wchar_t percentage[64];
		wchar_t text[64];
		int number_of_cars;
		int number_of_cars_in_collection;
		int number_of_tracks;
		int number_of_tracks_in_collection;
		int number_of_modes;
		int number_of_modes_in_collection;
		int number_of_trophies;
		int number_of_trophies_in_collection;

		state_number_of_rows = 0;
		button = get_ui_object(state_screen, L"BUTTON1");
		driver_name = get_ui_object(state_screen, L"DRIVERNAME");
		rating = get_ui_object(state_screen, L"RATING");
		ui_object_destroy_list_items(names);
		ui_object_destroy_list_items(values);
		fn_set_ui_object_function[button->type](button, state_button_select_function);
		func_4a5980(button);
		safe_swprintf(text, 64, L"%s", func_4a0fb0(get_current_driver_profile_index()));
		fn_set_ui_object_text[driver_name->type](driver_name, text);
		safe_swprintf(text, 64, L"");
		safe_swprintf(percentage, 64, L" (%d%%)", 2);
		safe_wcscat(text, 64, get_text(data_590d20));
		safe_wcscat(text, 128, percentage);
		fn_set_ui_object_text[rating->type](rating, text);
		number_of_cars = 2;
		number_of_cars_in_collection = 2;
		number_of_tracks = 2;
		number_of_tracks_in_collection = 2;
		number_of_modes = 2;
		number_of_modes_in_collection = 2;
		number_of_trophies = 2;
		number_of_trophies_in_collection = 2;
		safe_swprintf(text, 64, L"%s:", get_text(0x128));
		add_to_pop_up_list(text, names, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%d/%d", number_of_cars_in_collection, number_of_cars);
		add_to_pop_up_list(text, values, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%s:", get_text(0x12b));
		add_to_pop_up_list(text, names, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%d/%d", number_of_tracks_in_collection, number_of_tracks);
		add_to_pop_up_list(text, values, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%s:", get_text(0x12a));
		add_to_pop_up_list(text, names, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%d/%d", number_of_modes_in_collection, number_of_modes);
		add_to_pop_up_list(text, values, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%s:", get_text(0x12c));
		add_to_pop_up_list(text, names, 0, 0, 1, data_8d9f88);
		safe_swprintf(text, 64, L"%d/%d", number_of_trophies_in_collection, number_of_trophies);
		add_to_pop_up_list(text, values, 0, 0, 1, data_8d9f88);
		state_number_of_rows = 2;
		safe_swprintf(text, 64, L"%s", get_text_with_number(0x129, 2));
		fn_set_ui_object_text[button->type](button, text);
		func_4a2980(obj, 0x1a1, 0, 1);
		func_4a36a0(state_screen, 0x647);
	}
	else
	{
		ui_object_destroy_list_items(names);
		ui_object_destroy_list_items(values);
	}
}

// FUNCTION: 0x4c3c60
UI_OBJECT *get_ui_state_screen(void)
{
	return state_screen;
}

// FUNCTION: 0x4c3c70
void state_button_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	data_5918ac = 9;
}

// FUNCTION: 0x4c3c90
void state_screen_draw_function(UI_OBJECT *obj, int arg)
{
}
