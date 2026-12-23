/* \fr3\source\ui\ui_scrns\ui_disp.c: the display options screen (UI\DISP.UI): speedometer, track map and split screen,
   switched with the arrows. Names are FR2's; its static functions carry a display_options_ prefix here (match.py keys names
   across files). */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <snd_init.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_scrns.h>
#include <ui_init.h>

#define NUM_DISPLAY_OPTIONS 5
#define DISPLAY_OPTION_SPEEDO 1
#define DISPLAY_OPTION_TRACK_MAP 2
#define DISPLAY_OPTION_SCREEN 3
#define DISPLAY_OPTION_POSITION_SCREEN 4

extern int func_49c960(void);										/* is a race running? */
extern int get_driver_profile_screen_mode(void);
extern int get_driver_profile_speed_units(void);
extern int get_driver_profile_track_map_enabled(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a3190(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);

void display_options_screen_notify_function(UI_OBJECT *obj, int arg);
void display_options_button_highlighted_function(UI_OBJECT *obj, int arg);
void display_options_screen_update(void);
void display_options_select_function(UI_OBJECT *obj, int arg);
void display_options_save_data_and_exit(UI_OBJECT *obj, int arg);
void display_options_set_background(void);

wchar_t *display_option_names[NUM_DISPLAY_OPTIONS] = {L"Invalid", L"SPEEDO", L"TRACKMAP", L"SCREEN", L"POSSCREEN"};
UI_OBJECT *display_options_right_arrow = 0;
UI_OBJECT *display_options_left_arrow = 0;
UI_OBJECT *display_options_menu_bar = 0;
UI_OBJECT *display_options_menu_bar_icons = 0;
UI_OBJECT *display_options_screen = 0;
int display_options_current_button = -1;
int display_options_data_value[NUM_DISPLAY_OPTIONS];
UI_OBJECT *display_options_button_value[NUM_DISPLAY_OPTIONS];
UI_OBJECT *display_options_button[NUM_DISPLAY_OPTIONS];

// FUNCTION: 0x4b1a20
void initialise_ui_display_options_screens(void)
{
	int button_index;
	wchar_t buffer[32];
	UI_OBJECT *moving_window;

	display_options_screen = get_screen_ui_object(L"UI\\DISP.UI");
	fn_set_ui_object_notify_on[display_options_screen->type](display_options_screen, 3);
	fn_set_ui_object_function[display_options_screen->type](display_options_screen, display_options_screen_notify_function);
	display_options_left_arrow = get_ui_object(display_options_screen, L"LEFTARROW");
	display_options_right_arrow = get_ui_object(display_options_screen, L"RIGHTARROW");
	display_options_menu_bar = get_ui_object(display_options_screen, L"MENUBAR");
	display_options_menu_bar_icons = get_ui_object(display_options_screen, L"MENUBAR_ICONS");
	for (button_index = 1; button_index < NUM_DISPLAY_OPTIONS; button_index++)
	{
		display_options_data_value[button_index] = 1;
		display_options_button[button_index] = get_ui_object(display_options_screen, display_option_names[button_index]);
		if (button_index == DISPLAY_OPTION_POSITION_SCREEN)
			display_options_button_value[button_index] = 0;
		else
		{
			safe_swprintf(buffer, 32, L"%s%s", display_option_names[button_index], L"NUMBER");
			display_options_button_value[button_index] = get_ui_object(display_options_screen, buffer);
		}
		fn_set_ui_object_item_number[display_options_button[button_index]->type](display_options_button[button_index],
			button_index);
		fn_set_ui_object_function[display_options_button[button_index]->type](display_options_button[button_index],
			display_options_select_function);
		fn_set_ui_object_highlighted_function[display_options_button[button_index]->type](
			display_options_button[button_index], display_options_button_highlighted_function);
		if (button_index == DISPLAY_OPTION_POSITION_SCREEN)
			fn_set_ui_object_drawable[display_options_button[button_index]->type](display_options_button[button_index], 0);
		else if (button_index == DISPLAY_OPTION_SCREEN)
		{
			fn_set_ui_object_drawable[display_options_button[button_index]->type](display_options_button[button_index], 0);
			fn_set_ui_object_drawable[display_options_button_value[button_index]->type](
				display_options_button_value[button_index], 0);
		}
	}
	moving_window = get_ui_object(display_options_screen, L"MOVINGWINDOW");
	fn_set_ui_object_virtual_y[moving_window->type](moving_window, 0.075f);
}

// FUNCTION: 0x4b1bd0
void display_options_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		display_options_data_value[DISPLAY_OPTION_SPEEDO] = get_driver_profile_speed_units();
		display_options_data_value[DISPLAY_OPTION_TRACK_MAP] = get_driver_profile_track_map_enabled();
		display_options_data_value[DISPLAY_OPTION_SCREEN] = get_driver_profile_screen_mode();
		if (func_49c960())
		{
			fn_set_ui_object_font_colour[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], ui_disabled_colour.r, ui_disabled_colour.g,
				ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_disabled[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], 1);
			fn_set_ui_object_drawable[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], 0);
			fn_set_ui_object_drawable[display_options_button_value[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button_value[DISPLAY_OPTION_SPEEDO], 0);
			set_ui_selected_object(display_options_button[DISPLAY_OPTION_TRACK_MAP]);
		}
		else
		{
			fn_set_ui_object_font_colour[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], ui_text_colour.r, ui_text_colour.g, ui_text_colour.b,
				ui_text_colour.a);
			fn_set_ui_object_disabled[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], 0);
			fn_set_ui_object_drawable[display_options_button[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button[DISPLAY_OPTION_SPEEDO], 1);
			fn_set_ui_object_drawable[display_options_button_value[DISPLAY_OPTION_SPEEDO]->type](
				display_options_button_value[DISPLAY_OPTION_SPEEDO], 1);
			if (display_options_current_button == -1)
				set_ui_selected_object(display_options_button[DISPLAY_OPTION_SPEEDO]);
			else
				set_ui_selected_object(display_options_button[display_options_current_button]);
		}
		func_4a2980(obj, 0x1b7, 1, 1);
		display_options_set_background();
		display_options_screen_update();
		fn_set_ui_object_x_start[display_options_menu_bar->type](display_options_menu_bar,
			fn_get_ui_object_x_end[display_options_menu_bar->type](display_options_menu_bar));
		fn_set_ui_object_y_start[display_options_menu_bar->type](display_options_menu_bar,
			fn_get_ui_object_y_end[display_options_menu_bar->type](display_options_menu_bar));
		fn_set_ui_object_x_start[display_options_left_arrow->type](display_options_left_arrow,
			fn_get_ui_object_x_end[display_options_left_arrow->type](display_options_left_arrow));
		fn_set_ui_object_y_start[display_options_left_arrow->type](display_options_left_arrow,
			fn_get_ui_object_y_end[display_options_left_arrow->type](display_options_left_arrow));
		fn_set_ui_object_x_start[display_options_right_arrow->type](display_options_right_arrow,
			fn_get_ui_object_x_end[display_options_right_arrow->type](display_options_right_arrow));
		fn_set_ui_object_y_start[display_options_right_arrow->type](display_options_right_arrow,
			fn_get_ui_object_y_end[display_options_right_arrow->type](display_options_right_arrow));
		set_back_event_function_ptr((void (*)(void))display_options_save_data_and_exit);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4b1e10
UI_OBJECT *get_ui_display_options_screen(void)
{
	return display_options_screen;
}

// FUNCTION: 0x4b1e30
void display_options_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);
	float x = 0.0f;
	float virtual_x;
	float offset;
	UI_OBJECT *icon;

	display_options_current_button = button_id;
	if (arg)
	{
		int *direction = (int *)arg;

		if (*direction == 3)
			display_options_data_value[button_id]++;
		else if (*direction == 2)
			display_options_data_value[button_id]--;
		if (*direction == 3 || *direction == 2)
		{
			switch (button_id)
			{
				case DISPLAY_OPTION_SCREEN:
					if (display_options_data_value[button_id] <= 0)
						display_options_data_value[button_id] = 2;
					else if (display_options_data_value[button_id] >= 3)
						display_options_data_value[button_id] = 1;
					play_application_2d_sound_effect(8);
					break;
				case DISPLAY_OPTION_SPEEDO:
					if (display_options_data_value[button_id] <= 0)
						display_options_data_value[button_id] = 2;
					else if (display_options_data_value[button_id] >= 3)
						display_options_data_value[button_id] = 1;
					play_application_2d_sound_effect(8);
					break;
				case DISPLAY_OPTION_TRACK_MAP:
					if (display_options_data_value[button_id] < 0)
						display_options_data_value[button_id] = 1;
					else if (display_options_data_value[button_id] > 1)
						display_options_data_value[button_id] = 0;
					play_application_2d_sound_effect(8);
					break;
				case DISPLAY_OPTION_POSITION_SCREEN:
					display_options_data_value[button_id] = 0;
					break;
				case 0:
				default:
#line 384 "\fr3\source\ui\ui_scrns\ui_disp.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button id");
					break;
			}
		}
	}
	display_options_screen_update();
	icon = get_ui_object(display_options_screen, L"MENUBAR_ICON");
	virtual_x = fn_get_ui_object_virtual_x[icon->type](icon);
	offset = (fn_get_ui_object_virtual_y_size[display_options_menu_bar->type](display_options_menu_bar) -
		fn_get_ui_object_virtual_y_size[display_options_left_arrow->type](display_options_left_arrow)) * 0.5f;
	fn_set_ui_object_x_start[display_options_menu_bar->type](display_options_menu_bar,
		fn_get_ui_object_x_end[display_options_menu_bar->type](display_options_menu_bar));
	fn_set_ui_object_y_start[display_options_menu_bar->type](display_options_menu_bar,
		fn_get_ui_object_y_end[display_options_menu_bar->type](display_options_menu_bar));
	fn_set_ui_object_y_start[display_options_left_arrow->type](display_options_left_arrow,
		fn_get_ui_object_y_end[display_options_menu_bar->type](display_options_menu_bar) + offset);
	fn_set_ui_object_y_start[display_options_right_arrow->type](display_options_right_arrow,
		fn_get_ui_object_y_end[display_options_menu_bar->type](display_options_menu_bar) + offset);
	if (button_id == DISPLAY_OPTION_POSITION_SCREEN)
	{
		x = fn_get_ui_object_x_end[obj->type](obj);
		fn_set_ui_object_virtual_x[display_options_right_arrow->type](display_options_right_arrow,
			fn_get_ui_object_virtual_x[display_options_left_arrow->type](display_options_left_arrow));
	}
	else
	{
		x = fn_get_ui_object_x_end[display_options_right_arrow->type](display_options_right_arrow) +
			fn_get_ui_object_x_size_end[display_options_right_arrow->type](display_options_right_arrow);
		x -= 1.0f;
	}
	fn_set_ui_object_x_end[display_options_menu_bar->type](display_options_menu_bar, x + virtual_x);
	fn_set_ui_object_y_end[display_options_menu_bar->type](display_options_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	fn_set_ui_object_y_end[display_options_left_arrow->type](display_options_left_arrow,
		fn_get_ui_object_y_end[obj->type](obj) + offset);
	fn_set_ui_object_y_end[display_options_right_arrow->type](display_options_right_arrow,
		fn_get_ui_object_y_end[obj->type](obj) + offset);
	reset_position_time_values(display_options_menu_bar);
	reset_position_time_values(display_options_left_arrow);
	reset_position_time_values(display_options_right_arrow);
}

// FUNCTION: 0x4b21b0
void display_options_screen_update(void)
{
	int button_id;
	wchar_t text[32];

	for (button_id = 1; button_id < NUM_DISPLAY_OPTIONS; button_id++)
	{
		switch (button_id)
		{
			case DISPLAY_OPTION_SPEEDO:
				if (display_options_data_value[button_id] == 2)
					safe_swprintf(text, 32, L"%s", get_text(0x2b5));
				else
					safe_swprintf(text, 32, L"%s", get_text(0x2b0));
				fn_set_ui_object_text[display_options_button_value[button_id]->type](display_options_button_value[button_id],
					text);
				break;
			case DISPLAY_OPTION_TRACK_MAP:
				if (display_options_data_value[button_id] == 0)
					safe_swprintf(text, 32, L"%s", get_text(0x2b8));
				else
					safe_swprintf(text, 32, L"%s", get_text(0x2ba));
				fn_set_ui_object_text[display_options_button_value[button_id]->type](display_options_button_value[button_id],
					text);
				break;
			case DISPLAY_OPTION_SCREEN:
				switch (display_options_data_value[button_id])
				{
					case 1:
						safe_swprintf(text, 32, L"%s", get_text(0xfe));
						break;
					case 2:
						safe_swprintf(text, 32, L"%s", get_text(0xff));
						break;
					case 0:
					default:
#line 561 "\fr3\source\ui\ui_scrns\ui_disp.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("unhandled GAMEDATA_SCREEN_TYPE");
						break;
				}
				fn_set_ui_object_text[display_options_button_value[button_id]->type](display_options_button_value[button_id],
					text);
				break;
			case DISPLAY_OPTION_POSITION_SCREEN:
				break;
			case 0:
			default:
#line 580 "\fr3\source\ui\ui_scrns\ui_disp.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled button id");
				break;
		}
		if (get_ui_selected_object() == display_options_button[button_id])
		{
			if (button_id == DISPLAY_OPTION_POSITION_SCREEN)
			{
				fn_set_ui_object_drawable[display_options_left_arrow->type](display_options_left_arrow, 0);
				fn_set_ui_object_drawable[display_options_right_arrow->type](display_options_right_arrow, 0);
				fn_set_ui_object_drawable[display_options_menu_bar_icons->type](display_options_menu_bar_icons, 1);
			}
			else
			{
				fn_set_ui_object_drawable[display_options_left_arrow->type](display_options_left_arrow, 1);
				fn_set_ui_object_drawable[display_options_right_arrow->type](display_options_right_arrow, 1);
				fn_set_ui_object_drawable[display_options_menu_bar_icons->type](display_options_menu_bar_icons, 0);
			}
		}
		if (button_id != DISPLAY_OPTION_POSITION_SCREEN)
		{
			func_4a2fd0(display_options_button_value[button_id], display_options_button[button_id]);
			if (get_ui_selected_object() == display_options_button[button_id])
			{
				float x = fn_get_ui_object_x_end[display_options_right_arrow->type](display_options_right_arrow);

				func_4a3190(display_options_button_value[button_id], display_options_left_arrow, display_options_right_arrow);
				fn_set_ui_object_x_start[display_options_right_arrow->type](display_options_right_arrow, x);
			}
		}
	}
}

// FUNCTION: 0x4b23f0
void display_options_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	ui_select_sound_effect = 9;
}

// FUNCTION: 0x4b2410
void display_options_save_data_and_exit(UI_OBJECT *obj, int arg)
{
	UI_DATA_OUTPUT_STRUCT *data_output_ptr = get_ui_data_output_ptr();

	add_ui_data_item_int(data_output_ptr, 0x3f, display_options_data_value[DISPLAY_OPTION_SCREEN]);
	add_ui_data_item_int(data_output_ptr, 0x42, display_options_data_value[DISPLAY_OPTION_SPEEDO]);
	add_ui_data_item_int(data_output_ptr, 0x43, display_options_data_value[DISPLAY_OPTION_TRACK_MAP]);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4b2460
void display_options_set_background(void)
{
	UI_OBJECT *title = get_ui_object(display_options_screen, L"TITLE");
	UI_OBJECT *dark_strip = get_ui_object(display_options_screen, L"IN_GAME_DARK_STRIP");
	UI_OBJECT *back_icon = get_ui_object(display_options_screen, L"BACK_ICON");
	UI_OBJECT *back_text = get_ui_object(display_options_screen, L"BACK_TEXT");

	if (func_49c960())
	{
		int i;

		fn_set_ui_object_texture_graphic_enum[display_options_screen->type](display_options_screen, 0);
		fn_set_ui_object_clear[display_options_screen->type](display_options_screen, 1);
		fn_set_ui_object_drawable[title->type](title, 0);
		fn_set_ui_object_drawable[dark_strip->type](dark_strip, 1);
		for (i = 1; i < NUM_DISPLAY_OPTIONS; i++)
		{
			fn_set_ui_object_font_colour[display_options_button[i]->type](display_options_button[i],
				ui_grey_button_text_colour.r, ui_grey_button_text_colour.g, ui_grey_button_text_colour.b,
				ui_grey_button_text_colour.a);
			fn_set_ui_object_highlighted_font_colour[display_options_button[i]->type](display_options_button[i],
				ui_highlighted_text_colour.r, ui_highlighted_text_colour.g, ui_highlighted_text_colour.b,
				ui_highlighted_text_colour.a);
		}
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.364518f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.34585f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0xcc, 0xcc, 0xcc, 0xff);
	}
	else
	{
		fn_set_ui_object_texture_graphic_enum[display_options_screen->type](display_options_screen,
			get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\350.PSD"));
		fn_set_ui_object_clear[display_options_screen->type](display_options_screen, 0);
		fn_set_ui_object_drawable[title->type](title, 1);
		fn_set_ui_object_drawable[dark_strip->type](dark_strip, 0);
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.51666f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.495833f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0, 0, 0, 0xff);
	}
}
