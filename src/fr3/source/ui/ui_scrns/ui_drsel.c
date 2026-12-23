/* \fr3\source\ui\ui_scrns\ui_drsel.c: the driver profile slot screen (UI\DRSEL.UI): three profile slots plus LOAD and
   SAVE, with the overwrite and delete confirmations. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <safestr.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_msgbx.h>

extern int get_gameflow_current_ui_module_type(void);
extern int get_current_driver_profile_index(void);
extern void set_driver_profile_to_default_values(int index);
extern int get_driver_profile_used_flag(int index);
extern wchar_t *get_driver_profile_name(int index);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *obj, int text);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern void *get_enter_graphic(void);
extern void *get_key_c_graphic(void);

#define NUM_DRSEL_BUTTONS 3

void drsel_screen_notify_function(UI_OBJECT *obj, int arg);
void drsel_button_highlighted_function(UI_OBJECT *obj, int arg);
void drsel_select_function(UI_OBJECT *obj, int arg);
void drsel_overwrite_function(UI_OBJECT *obj, int arg);
void drsel_overwrite_events(void);
void drsel_delete_pressed(EVENT *event);
void drsel_update_texts(void);
void drsel_delete_confirm_function(UI_OBJECT *obj, int arg);
void drsel_create_buttons(void);
void drsel_blank_function(void);

/* The BSS order (ours 0x8da410) is the hash order of the names, so these seven are named to land where the original
   has them: select_label, save, delete_graphic, delete_string, select_graphic, slot_array, load_button. */
UI_OBJECT *drsel_screen = 0;
UI_OBJECT *drsel_select_label;
UI_OBJECT *drsel_save;
UI_OBJECT *drsel_delete_graphic;
UI_OBJECT *drsel_delete_string;
UI_OBJECT *drsel_select_graphic;
UI_OBJECT *drsel_slot_array[NUM_DRSEL_BUTTONS];
UI_OBJECT *drsel_load_button;

// FUNCTION: 0x4b2c10
void initialise_ui_drsel_screens(void)
{
	drsel_screen = get_screen_ui_object(L"UI\\DRSEL.UI");
	fn_set_ui_object_notify_on[drsel_screen->type](drsel_screen, 3);
	fn_set_ui_object_function[drsel_screen->type](drsel_screen, drsel_screen_notify_function);
	drsel_select_graphic = get_ui_object(drsel_screen, L"SELECT_ICON");
	drsel_select_label = get_ui_object(drsel_screen, L"SELECT_TEXT");
	drsel_delete_graphic = get_ui_object(drsel_screen, L"DELETE_ICON");
	drsel_delete_string = get_ui_object(drsel_screen, L"DELETE_TEXT");
	drsel_create_buttons();
}

// FUNCTION: 0x4b2ca0
void drsel_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int index = get_current_driver_profile_index();

		if (index < 0 || index >= NUM_DRSEL_BUTTONS)
			index = 0;
		set_ui_selected_object(drsel_slot_array[index]);
		func_4a2980(obj, 0x1a5, 1, 0);
		fn_set_ui_object_texture_graphic[drsel_select_graphic->type](drsel_select_graphic, get_enter_graphic());
		fn_set_ui_object_texture_graphic[drsel_delete_graphic->type](drsel_delete_graphic, get_key_c_graphic());
		drsel_update_texts();
		push_overlay_events(drsel_overwrite_events, "UI_DRSEL overwrite event overlay");
		set_back_event_function_ptr(drsel_blank_function);
	}
	else
	{
		pop_events(drsel_overwrite_events);
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4b2d60
UI_OBJECT *get_ui_drsel_screen(void)
{
	return drsel_screen;
}

// FUNCTION: 0x4b2d70
void drsel_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (!arg)
		drsel_update_texts();
	func_4a3da0(drsel_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4b2da0
void drsel_select_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	get_gameflow_current_ui_module_type();
	if (item >= NUM_DRSEL_BUTTONS)
	{
		reset_ui_object(obj);
		activate_a_popup_box(get_text(0x151), 1, drsel_delete_confirm_function, 1);
	}
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x19, item);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4b2e00
void drsel_overwrite_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	deactivate_a_popup_box();
	switch (item)
	{
		case 0x64:
		{
			int index = fn_get_ui_object_item_number[get_ui_selected_object()->type](get_ui_selected_object());

			set_driver_profile_to_default_values(index);
			drsel_update_texts();
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x19, index);
			set_game_flow_ui_module_state(2);
			break;
		}
		case 0x65:
			break;
		default:
		{
			int index = fn_get_ui_object_item_number[get_ui_selected_object()->type](get_ui_selected_object());

			set_driver_profile_to_default_values(index);
			drsel_update_texts();
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x19, index);
			set_game_flow_ui_module_state(2);
			break;
		}
	}
}

// FUNCTION: 0x4b2e60
void drsel_overwrite_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_C, 0), EVENT_TYPE_PRESSED,
		drsel_delete_pressed, 0);
}

// FUNCTION: 0x4b2e90
void drsel_delete_pressed(EVENT *event)
{
	int index = fn_get_ui_object_item_number[get_ui_selected_object()->type](get_ui_selected_object());

	if (get_driver_profile_used_flag(index))
		activate_a_popup_box(get_text_with_name(0x513, get_driver_profile_name(index)), 1, drsel_overwrite_function, 1);
}

// FUNCTION: 0x4b2ee0
void drsel_update_texts(void)
{
	int index;
	int i;
	int used;
	wchar_t name[32];

	get_ui_selected_object();
	index = fn_get_ui_object_item_number[get_ui_selected_object()->type](get_ui_selected_object());
	used = 0;
	if (index >= NUM_DRSEL_BUTTONS)
	{
		fn_set_ui_object_text[drsel_select_label->type](drsel_select_label, get_text(0x47d));
		func_4a36a0(drsel_screen, 0x64a);
	}
	else if (index < 0)
	{
		fn_set_ui_object_text[drsel_select_label->type](drsel_select_label, get_text(0x47e));
		func_4a36a0(drsel_screen, 0x64d);
	}
	else if (get_driver_profile_used_flag(index))
	{
		wchar_t *profile = get_driver_profile_name(index);

		fn_set_ui_object_text[drsel_select_label->type](drsel_select_label, get_text_with_name(0x47f, profile));
		func_4a36a0(drsel_screen, 0x14a);
		used = 1;
	}
	else
	{
		wchar_t *profile = get_driver_profile_name(index);

		fn_set_ui_object_text[drsel_select_label->type](drsel_select_label, get_text(0x480));
		func_4a36a0(drsel_screen, 0x64c);
	}
	for (i = 0; i < NUM_DRSEL_BUTTONS; i++)
	{
		if (get_driver_profile_used_flag(i))
			safe_swprintf(name, 32, L"%d: %s", i + 1, get_driver_profile_name(i));
		else
			safe_swprintf(name, 32, L"%d: %s", i + 1, get_text(0x14d));
		fn_set_ui_object_text[drsel_slot_array[i]->type](drsel_slot_array[i], name);
	}
	if (used)
	{
		wchar_t *profile = get_driver_profile_name(index);

		fn_set_ui_object_text[drsel_delete_string->type](drsel_delete_string, get_text_with_name(0x481, profile));
	}
	fn_set_ui_object_drawable[drsel_delete_string->type](drsel_delete_string, used);
	fn_set_ui_object_drawable[drsel_delete_graphic->type](drsel_delete_graphic, used);
}

// FUNCTION: 0x4b30d0
void drsel_delete_confirm_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	deactivate_a_popup_box();
	switch (item)
	{
		case 0x64:
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x19, 3);
			set_game_flow_ui_module_state(2);
			break;
		case 0x65:
			break;
		default:
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x19, 3);
			set_game_flow_ui_module_state(2);
			break;
	}
}

// FUNCTION: 0x4b3110
void drsel_create_buttons(void)
{
	int i;
	wchar_t name[32];

	for (i = 0; i < NUM_DRSEL_BUTTONS; i++)
	{
		safe_swprintf(name, 32, L"BUTTON%d", i + 1);
		drsel_slot_array[i] = get_ui_object(drsel_screen, name);
		fn_set_ui_object_drawable[drsel_slot_array[i]->type](drsel_slot_array[i], 1);
		fn_set_ui_object_item_number[drsel_slot_array[i]->type](drsel_slot_array[i], i);
		fn_set_ui_object_function[drsel_slot_array[i]->type](drsel_slot_array[i], drsel_select_function);
		fn_set_ui_object_highlighted_function[drsel_slot_array[i]->type](drsel_slot_array[i], drsel_button_highlighted_function);
	}
	drsel_load_button = get_ui_object(drsel_screen, L"LOAD");
	drsel_save = get_ui_object(drsel_screen, L"SAVE");
	fn_set_ui_object_drawable[drsel_load_button->type](drsel_load_button, 0);
	fn_set_ui_object_drawable[drsel_save->type](drsel_save, 0);
	fn_set_ui_object_item_number[drsel_load_button->type](drsel_load_button, 3);
	fn_set_ui_object_function[drsel_load_button->type](drsel_load_button, drsel_select_function);
	fn_set_ui_object_highlighted_function[drsel_load_button->type](drsel_load_button, drsel_button_highlighted_function);
	fn_set_ui_object_item_number[drsel_save->type](drsel_save, -1);
	fn_set_ui_object_function[drsel_save->type](drsel_save, drsel_select_function);
	fn_set_ui_object_highlighted_function[drsel_save->type](drsel_save, drsel_button_highlighted_function);
}

// FUNCTION: 0x4b3260
void drsel_blank_function(void)
{
}
