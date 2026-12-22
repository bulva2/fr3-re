/* \fr3\source\ui\ui_scrns\ui_ernd.c (name after the others; original path unknown): the menu after a round of a competition
   (UI\ERND.UI): main menu, view replay, next round, save and retire. Names are ours. Original range 0x4cc450-0x4cc821. */

#include <rgb.h>
#include <soundgrp.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_init.h>

extern void func_4a2a30(UI_OBJECT *obj, int a, int b);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern void func_4b80c0(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void func_4b8560(void);
extern void func_4b8720(wchar_t *text, wchar_t *title);
extern int competition_has_more_stages(void);
extern int get_replay_finished(void);
extern int get_replay_frame_index(void);

enum ERND_BUTTONS
{
	ERND_INVALID,
	ERND_MAIN_MENU,
	ERND_VIEW_REPLAY,
	ERND_NEXT_ROUND,
	ERND_SAVE_GAME,
	ERND_RETIRE,
	NUM_ERND_BUTTONS
};

void ernd_screen_notify_function(UI_OBJECT *obj, int arg);
void ernd_select_function(UI_OBJECT *obj, int arg);
void ernd_main_menu_confirm_function(UI_OBJECT *obj, int arg);
void ernd_button_highlighted_function(UI_OBJECT *obj, int arg);
void ernd_screen_update(void);
void ernd_retire_confirm_function(UI_OBJECT *obj, int arg);

wchar_t *ernd_button_names[NUM_ERND_BUTTONS] = {L"Invalid", L"MAIN_MENU_BUTTON", L"VIEW_REPLAY_BUTTON", L"NEXT_ROUND_BUTTON",
	L"SAVE_GAME_BUTTON", L"RETIRE_COMP_BUTTON"};
int ernd_button_items[NUM_ERND_BUTTONS] = {0, 0x2d, 0x46, 0x2e, 0x2f, 0x37};
UI_OBJECT *ernd_screen = 0;
UI_OBJECT *ernd_buttons[NUM_ERND_BUTTONS];

// FUNCTION: 0x4cc450
void initialise_ui_ernd_screens(void)
{
	int i;

	ernd_screen = get_screen_ui_object(L"UI\\ERND.UI");
	func_4a2a30(ernd_screen, 0, 1);
	fn_set_ui_object_function[ernd_screen->type](ernd_screen, ernd_screen_notify_function);
	for (i = 1; i < NUM_ERND_BUTTONS; i++)
	{
		ernd_buttons[i] = get_ui_object(ernd_screen, ernd_button_names[i]);
		fn_set_ui_object_highlighted_function[ernd_buttons[i]->type](ernd_buttons[i], ernd_button_highlighted_function);
		fn_set_ui_object_function[ernd_buttons[i]->type](ernd_buttons[i], ernd_select_function);
		fn_set_ui_object_item_number[ernd_buttons[i]->type](ernd_buttons[i], ernd_button_items[i]);
	}
}

// FUNCTION: 0x4cc4e0
UI_OBJECT *get_ui_ernd_screen(void)
{
	return ernd_screen;
}

// FUNCTION: 0x4cc4f0
void ernd_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		int i;

		for (i = 1; i < NUM_ERND_BUTTONS; i++)
		{
			fn_set_ui_object_font_type[ernd_buttons[i]->type](ernd_buttons[i], 2);
			fn_set_ui_object_highlighted_font_type[ernd_buttons[i]->type](ernd_buttons[i], 2);
		}
		set_ui_selected_object(get_ui_object(ernd_screen, ernd_button_names[ERND_NEXT_ROUND]));
		fn_set_ui_object_drawable[ernd_buttons[ERND_MAIN_MENU]->type](ernd_buttons[ERND_MAIN_MENU], 1);
		fn_set_ui_object_drawable[ernd_buttons[ERND_SAVE_GAME]->type](ernd_buttons[ERND_SAVE_GAME], 1);
		fn_set_ui_object_drawable[ernd_buttons[ERND_RETIRE]->type](ernd_buttons[ERND_RETIRE], 1);
		fn_set_ui_object_text_enum[ernd_buttons[ERND_NEXT_ROUND]->type](ernd_buttons[ERND_NEXT_ROUND], 0x2e8);
		if (!competition_has_more_stages())
		{
			fn_set_ui_object_drawable[ernd_buttons[ERND_MAIN_MENU]->type](ernd_buttons[ERND_MAIN_MENU], 0);
			fn_set_ui_object_drawable[ernd_buttons[ERND_SAVE_GAME]->type](ernd_buttons[ERND_SAVE_GAME], 0);
			fn_set_ui_object_drawable[ernd_buttons[ERND_RETIRE]->type](ernd_buttons[ERND_RETIRE], 0);
			fn_set_ui_object_text_enum[ernd_buttons[ERND_NEXT_ROUND]->type](ernd_buttons[ERND_NEXT_ROUND], 0x240);
		}
		if (!get_replay_finished() || get_replay_frame_index())
		{
			fn_set_ui_object_disabled[ernd_buttons[ERND_VIEW_REPLAY]->type](ernd_buttons[ERND_VIEW_REPLAY], 1);
			fn_set_ui_object_font_colour[ernd_buttons[ERND_VIEW_REPLAY]->type](ernd_buttons[ERND_VIEW_REPLAY], ui_disabled_colour.r, ui_disabled_colour.g,
			ui_disabled_colour.b, ui_disabled_colour.a);
		}
		else
		{
			fn_set_ui_object_disabled[ernd_buttons[ERND_VIEW_REPLAY]->type](ernd_buttons[ERND_VIEW_REPLAY], 0);
			fn_set_ui_object_font_colour[ernd_buttons[ERND_VIEW_REPLAY]->type](ernd_buttons[ERND_VIEW_REPLAY], ui_grey_button_text_colour.r, ui_grey_button_text_colour.g,
			ui_grey_button_text_colour.b, ui_grey_button_text_colour.a);
			fn_set_ui_object_highlighted_font_colour[ernd_buttons[ERND_VIEW_REPLAY]->type](ernd_buttons[ERND_VIEW_REPLAY], ui_highlighted_text_colour.r, ui_highlighted_text_colour.g,
			ui_highlighted_text_colour.b, ui_highlighted_text_colour.a);
		}
		set_back_event_function_ptr(ernd_screen_update);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4cc6d0
void ernd_select_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *button = get_ui_selected_object();
	int item = fn_get_ui_object_item_number[button->type](button);

	if (item == 0x2d)
	{
		pause_all_sound_groups();
		func_4b80c0(get_text(0x595), 1, ernd_main_menu_confirm_function, 1);
		func_4b8720(get_text(0x2cf), get_text(0x2b6));
	}
	else if (item == 0x37)
	{
		pause_all_sound_groups();
		func_4b80c0(get_text(0x594), 1, ernd_retire_confirm_function, 1);
		func_4b8720(get_text(0x2cf), get_text(0x2b6));
	}
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), item, 0);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4cc760
void ernd_main_menu_confirm_function(UI_OBJECT *obj, int arg)
{
	int id = fn_get_ui_object_item_number[obj->type](obj);

	func_4b8560();
	switch (id)
	{
		case 101:
			resume_all_sound_groups();
			break;
		case 100:
		default:
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x2d, 0);
			set_game_flow_ui_module_state(2);
			break;
	}
}

// FUNCTION: 0x4cc7b0
void ernd_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	func_4a3da0(ernd_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4cc7d0
void ernd_screen_update(void)
{
}

// FUNCTION: 0x4cc7e0
void ernd_retire_confirm_function(UI_OBJECT *obj, int arg)
{
	int id = fn_get_ui_object_item_number[obj->type](obj);

	func_4b8560();
	switch (id)
	{
		case 101:
			resume_all_sound_groups();
			break;
		case 100:
		default:
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x37, 0);
			set_game_flow_ui_module_state(2);
			break;
	}
}
