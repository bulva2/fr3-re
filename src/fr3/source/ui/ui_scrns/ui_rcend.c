/* \fr3\source\ui\ui_scrns\ui_rcend.c: the race end menu (UI\RCEND.UI): replay, retry or exit, with a confirmation box for
   the last two. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <rgb.h>
#include <soundgrp.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_init.h>

extern void func_4a2ad0(UI_OBJECT *obj, int a, int b);
extern int get_replay_finished(void);
extern int get_replay_frame_index(void);
extern void *func_4929f0(void);
extern void func_4b80c0(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void func_4b8720(wchar_t *text, wchar_t *title);
extern void func_4b8560(void);

#define NUM_RACE_END_BUTTONS 4

void race_end_screen_notify_function(UI_OBJECT *obj, int arg);
void race_end_button_highlighted_function(UI_OBJECT *obj, int arg);
void race_end_select_function(UI_OBJECT *obj, int arg);
void race_end_retry_confirm_function(UI_OBJECT *obj, int arg);
void race_end_exit_confirm_function(UI_OBJECT *obj, int arg);
void race_end_white_background_time_function(UI_OBJECT *obj, int arg);
void race_end_screen_update(void);

wchar_t *race_end_button_names[NUM_RACE_END_BUTTONS] = {L"Invalid", L"REPLAY", L"RETRY", L"EXIT"};
UI_OBJECT *race_end_white_background = 0;
UI_OBJECT *race_end_buttons_window = 0;
UI_OBJECT *race_end_menu_bar = 0;
UI_OBJECT *race_end_screen = 0;
UI_OBJECT *race_end_buttons[NUM_RACE_END_BUTTONS];

// FUNCTION: 0x4bd690
void initialise_ui_race_end_screens(void)
{
	int i;

	race_end_screen = get_screen_ui_object(L"UI\\RCEND.UI");
	fn_set_ui_object_function[race_end_screen->type](race_end_screen, race_end_screen_notify_function);
	fn_set_ui_object_notify_on[race_end_screen->type](race_end_screen, 3);
	race_end_menu_bar = get_ui_object(race_end_screen, L"MENUBAR");
	race_end_buttons_window = get_ui_object(race_end_screen, L"BUTTONSWINDOW");
	race_end_white_background = get_ui_object(race_end_screen, L"WHITEBKG");
	for (i = 1; i < NUM_RACE_END_BUTTONS; i++)
	{
		race_end_buttons[i] = get_ui_object(race_end_screen, race_end_button_names[i]);
		if (race_end_buttons[i])
		{
			switch (i)
			{
				case 1:
					fn_set_ui_object_item_number[race_end_buttons[i]->type](race_end_buttons[i], 1);
					break;
				case 2:
					fn_set_ui_object_item_number[race_end_buttons[i]->type](race_end_buttons[i], 2);
					break;
				case 3:
					fn_set_ui_object_item_number[race_end_buttons[i]->type](race_end_buttons[i], 4);
					break;
				default:
#line 106 "\fr3\source\ui\ui_scrns\ui_rcend.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case in race end");
					break;
			}
			fn_set_ui_object_function[race_end_buttons[i]->type](race_end_buttons[i], race_end_select_function);
			fn_set_ui_object_highlighted_function[race_end_buttons[i]->type](race_end_buttons[i],
				race_end_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4bd7b0
void race_end_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int i;

	if (!fn_get_ui_object_drawable[obj->type](obj))
	{
		set_back_event_function_ptr(0);
		return;
	}
	set_ui_selected_object(race_end_buttons[3]);
	func_4a2ad0(obj, 1, 0);
	reset_time_values(obj);
	for (i = 1; i < NUM_RACE_END_BUTTONS; i++)
	{
		if ((!get_replay_finished() || get_replay_frame_index()) && i == 1)
		{
			fn_set_ui_object_font_colour[race_end_buttons[i]->type](race_end_buttons[i], ui_disabled_colour.r, ui_disabled_colour.g,
				ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_disabled[race_end_buttons[i]->type](race_end_buttons[i], 1);
		}
		else
		{
			fn_set_ui_object_font_colour[race_end_buttons[i]->type](race_end_buttons[i], ui_grey_button_text_colour.r, ui_grey_button_text_colour.g,
				ui_grey_button_text_colour.b, ui_grey_button_text_colour.a);
			fn_set_ui_object_highlighted_font_colour[race_end_buttons[i]->type](race_end_buttons[i], ui_highlighted_text_colour.r,
				ui_highlighted_text_colour.g, ui_highlighted_text_colour.b, ui_highlighted_text_colour.a);
			fn_set_ui_object_disabled[race_end_buttons[i]->type](race_end_buttons[i], 0);
		}
		if (func_4929f0())
		{
			if (i == 1)
				fn_set_ui_object_drawable[race_end_buttons[i]->type](race_end_buttons[i], 0);
		}
		else if (i == 1)
			fn_set_ui_object_drawable[race_end_buttons[i]->type](race_end_buttons[i], 1);
	}
	fn_set_ui_object_drawable[race_end_buttons_window->type](race_end_buttons_window, 0);
	set_ui_object_time_function(race_end_white_background, race_end_white_background_time_function);
	set_back_event_function_ptr(race_end_screen_update);
}

// FUNCTION: 0x4bd960
UI_OBJECT *get_ui_race_end_screen(void)
{
	return race_end_screen;
}

// FUNCTION: 0x4bd970
void race_end_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg)
		return;
	fn_set_ui_object_x_start[race_end_menu_bar->type](race_end_menu_bar, fn_get_ui_object_x_end[race_end_menu_bar->type](race_end_menu_bar));
	fn_set_ui_object_y_start[race_end_menu_bar->type](race_end_menu_bar, fn_get_ui_object_y_end[race_end_menu_bar->type](race_end_menu_bar));
	fn_set_ui_object_x_end[race_end_menu_bar->type](race_end_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[race_end_menu_bar->type](race_end_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(race_end_menu_bar);
}

// FUNCTION: 0x4bda20
void race_end_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	if (type == 4)
	{
		pause_all_sound_groups();
		reset_ui_object(obj);
		func_4b80c0(get_text(0x1f8), 1, race_end_retry_confirm_function, 1);
		func_4b8720(get_text(0x2cf), get_text(0x2b6));
	}
	else if (type == 2)
	{
		pause_all_sound_groups();
		reset_ui_object(obj);
		func_4b80c0(get_text(0x1fb), 1, race_end_exit_confirm_function, 1);
		func_4b8720(get_text(0x2cf), get_text(0x2b6));
	}
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x33, type);
		set_game_flow_ui_module_state(2);
	}
}

// FUNCTION: 0x4bdac0
void race_end_retry_confirm_function(UI_OBJECT *obj, int arg)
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
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x33, fn_get_ui_object_item_number[race_end_buttons[3]->type](race_end_buttons[3]));
			set_game_flow_ui_module_state(2);
			break;
	}
}

// FUNCTION: 0x4bdb10
void race_end_exit_confirm_function(UI_OBJECT *obj, int arg)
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
			add_ui_data_item_int(get_ui_data_output_ptr(), 0x33, fn_get_ui_object_item_number[race_end_buttons[2]->type](race_end_buttons[2]));
			set_game_flow_ui_module_state(2);
			break;
	}
}

// FUNCTION: 0x4bdb60
void race_end_white_background_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_drawable[race_end_buttons_window->type](race_end_buttons_window, 1);
}

// FUNCTION: 0x4bdb80
void race_end_screen_update(void)
{
}
