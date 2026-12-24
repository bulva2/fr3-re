/* \fr3\source\ui\ui_scrns\ui_gmopt.c: the game options screen (UI\GMOPT.UI): autosave and gears, switched with the arrows.
   Names are ours, after FR2's screen files. */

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

#define NUM_GAME_OPTIONS 3
#define GAME_OPTION_SAVE 1
#define GAME_OPTION_GEARS 2

typedef struct
{
	int unused;
	int save;
	UI_OBJECT *values[NUM_GAME_OPTIONS];
	int window;
	UI_OBJECT *buttons[NUM_GAME_OPTIONS];
	int gears;
} GAME_OPTIONS;

extern int get_gameflow_current_ui_module_type(void);
extern int get_autosave_enabled(void);
extern int get_driver_profile_automatic_gearbox_enabled(void);
extern int get_driver_profile_skill_level(UI_OBJECT *window);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a3190(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void func_4a4d40(UI_OBJECT *obj);

void game_options_screen_notify_function(UI_OBJECT *obj, int arg);
void game_options_update(void);
void game_options_highlighted_function(UI_OBJECT *obj, int arg);
void game_options_select_function(UI_OBJECT *obj, int arg);
void game_options_finish(UI_OBJECT *obj, int arg);

wchar_t *game_option_names[NUM_GAME_OPTIONS] = {L"Invalid", L"SAVE", L"GEARS"};
UI_OBJECT *game_options_screen = 0;
UI_OBJECT *game_options_menu_bar = 0;
UI_OBJECT *game_options_left_arrow = 0;
UI_OBJECT *game_options_right_arrow = 0;
UI_OBJECT *game_options_bottom_bar = 0;
GAME_OPTIONS game_options;

// FUNCTION: 0x4b4780
void initialise_ui_game_options_screens(void)
{
	int i;
	wchar_t text[32];

	game_options.window = -1;
	game_options.unused = -1;
	game_options.save = -1;
	game_options_screen = get_screen_ui_object(L"UI\\GMOPT.UI");
	fn_set_ui_object_notify_on[game_options_screen->type](game_options_screen, 3);
	fn_set_ui_object_function[game_options_screen->type](game_options_screen, game_options_screen_notify_function);
	game_options_menu_bar = get_ui_object(game_options_screen, L"MENUBAR");
	game_options_left_arrow = get_ui_object(game_options_screen, L"LEFTARROW");
	game_options_right_arrow = get_ui_object(game_options_screen, L"RIGHTARROW");
	game_options_bottom_bar = get_ui_object(game_options_screen, L"VERTICAL_BOTTOM_BAR");
	for (i = 1; i < NUM_GAME_OPTIONS; i++)
	{
		game_options.buttons[i] = get_ui_object(game_options_screen, game_option_names[i]);
		safe_swprintf(text, 32, L"%s%s", game_option_names[i], L"NUMBER");
		game_options.values[i] = get_ui_object(game_options_screen, text);
		if (game_options.buttons[i])
		{
			fn_set_ui_object_item_number[game_options.buttons[i]->type](game_options.buttons[i], i);
			fn_set_ui_object_function[game_options.buttons[i]->type](game_options.buttons[i], game_options_select_function);
			fn_set_ui_object_highlighted_function[game_options.buttons[i]->type](game_options.buttons[i],
				game_options_highlighted_function);
		}
	}
}

// FUNCTION: 0x4b48d0
void game_options_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *save;
		UI_OBJECT *window;

		func_4a4d40(game_options_bottom_bar);
		window = get_ui_object(game_options_screen, L"MOVINGWINDOW");
		game_options.window = get_driver_profile_skill_level(window);
		game_options.save = get_autosave_enabled();
		game_options.gears = get_driver_profile_automatic_gearbox_enabled();
		fn_set_ui_object_virtual_y[window->type](window, -0.2f);
		if (get_gameflow_current_ui_module_type() == 13)
		{
			func_4a2980(obj, 0x1a9, 1, 1);
			fn_set_ui_object_drawable[game_options_bottom_bar->type](game_options_bottom_bar, 1);
		}
		else
		{
			func_4a2980(obj, 0x1b8, 0, 1);
			fn_set_ui_object_drawable[game_options_bottom_bar->type](game_options_bottom_bar, 0);
		}
		save = get_ui_object(game_options_screen, L"SAVE");
		fn_set_ui_object_font_colour[save->type](save, ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		fn_set_ui_object_highlighted_font_colour[save->type](save, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
		fn_set_ui_object_disabled[game_options.values[GAME_OPTION_SAVE]->type](game_options.values[GAME_OPTION_SAVE], 0);
		fn_set_ui_object_font_colour[game_options.values[GAME_OPTION_SAVE]->type](game_options.values[GAME_OPTION_SAVE],
			ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
		set_ui_selected_object(game_options.buttons[GAME_OPTION_SAVE]);
		game_options_update();
		if (get_gameflow_current_ui_module_type() != 13)
			set_back_event_function_ptr((void (*)(void))game_options_finish);
		{
			UI_OBJECT *icons = get_ui_object(game_options_screen, L"MENUBAR_ICONS");

			fn_set_ui_object_drawable[icons->type](icons, 0);
		}
		fn_set_ui_object_x_start[game_options_menu_bar->type](game_options_menu_bar,
			fn_get_ui_object_x_end[game_options_menu_bar->type](game_options_menu_bar));
		fn_set_ui_object_y_start[game_options_menu_bar->type](game_options_menu_bar,
			fn_get_ui_object_y_end[game_options_menu_bar->type](game_options_menu_bar));
		fn_set_ui_object_x_start[game_options_left_arrow->type](game_options_left_arrow,
			fn_get_ui_object_x_end[game_options_left_arrow->type](game_options_left_arrow));
		fn_set_ui_object_y_start[game_options_left_arrow->type](game_options_left_arrow,
			fn_get_ui_object_y_end[game_options_left_arrow->type](game_options_left_arrow));
		fn_set_ui_object_x_start[game_options_right_arrow->type](game_options_right_arrow,
			fn_get_ui_object_x_end[game_options_right_arrow->type](game_options_right_arrow));
		fn_set_ui_object_y_start[game_options_right_arrow->type](game_options_right_arrow,
			fn_get_ui_object_y_end[game_options_right_arrow->type](game_options_right_arrow));
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4b4b50
UI_OBJECT *get_ui_game_options_screen(void)
{
	return game_options_screen;
}

// FUNCTION: 0x4b4b60
void game_options_update(void)
{
	int i;
	wchar_t text[32];

	fn_set_ui_object_disabled[game_options.buttons[GAME_OPTION_GEARS]->type](game_options.buttons[GAME_OPTION_GEARS], 0);
	fn_set_ui_object_font_colour[game_options.buttons[GAME_OPTION_GEARS]->type](game_options.buttons[GAME_OPTION_GEARS],
		ui_text_colour.r, ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
	fn_set_ui_object_highlighted_font_colour[game_options.buttons[GAME_OPTION_GEARS]->type](
		game_options.buttons[GAME_OPTION_GEARS], ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
	for (i = 1; i < NUM_GAME_OPTIONS; i++)
	{
		func_4a2fd0(game_options.values[i], game_options.buttons[i]);
		switch (i)
		{
			case GAME_OPTION_SAVE:
				if (!fn_get_ui_object_disabled[game_options.values[i]->type](game_options.values[i]))
				{
					if (game_options.save)
						safe_swprintf(text, 32, L"%s", get_text(0x2ba));
					else
						safe_swprintf(text, 32, L"%s", get_text(0x2b8));
					fn_set_ui_object_font_colour[game_options.values[i]->type](game_options.values[i], ui_text_colour.r,
						ui_text_colour.g, ui_text_colour.b, ui_text_colour.a);
				}
				else
				{
					game_options.save = 0;
					safe_swprintf(text, 32, L"%s", get_text(0x2b8));
					fn_set_ui_object_font_colour[game_options.values[i]->type](game_options.values[i], ui_disabled_colour.r,
						ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
				}
				fn_set_ui_object_text[game_options.values[i]->type](game_options.values[i], text);
				break;
			case GAME_OPTION_GEARS:
				if (game_options.gears)
					safe_swprintf(text, 32, L"%s", get_text(0x113));
				else
					safe_swprintf(text, 32, L"%s", get_text(0x114));
				fn_set_ui_object_text[game_options.values[i]->type](game_options.values[i], text);
				break;
			default:
#line 336 "\fr3\source\ui\ui_scrns\ui_gmopt.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled button id");
				break;
		}
		if (get_ui_selected_object() == game_options.buttons[i])
		{
			float x = fn_get_ui_object_x_end[game_options_right_arrow->type](game_options_right_arrow);

			func_4a3190(game_options.values[i], game_options_left_arrow, game_options_right_arrow);
			fn_set_ui_object_x_start[game_options_right_arrow->type](game_options_right_arrow, x);
		}
	}
}

// FUNCTION: 0x4b4dd0
void game_options_highlighted_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);
	float x;
	float virtual_x;
	float offset;
	UI_OBJECT *icon;

	if (arg)
	{
		int *direction = (int *)arg;

		if (*direction == 3 || *direction == 2)
		{
			switch (item)
			{
				case GAME_OPTION_SAVE:
					if (fn_get_ui_object_disabled[game_options.buttons[GAME_OPTION_SAVE]->type](
							game_options.buttons[GAME_OPTION_SAVE]))
						game_options.save = 0;
					else
					{
						game_options.save = !game_options.save;
						play_application_2d_sound_effect(8);
					}
					break;
				case GAME_OPTION_GEARS:
					game_options.gears = !game_options.gears;
					play_application_2d_sound_effect(8);
					break;
				default:
#line 439 "\fr3\source\ui\ui_scrns\ui_gmopt.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button id %d", item);
					break;
			}
		}
	}
	game_options_update();
	icon = get_ui_object(game_options_screen, L"MENUBAR_ICON");
	virtual_x = fn_get_ui_object_virtual_x[icon->type](icon);
	offset = (fn_get_ui_object_virtual_y_size[game_options_menu_bar->type](game_options_menu_bar) -
		fn_get_ui_object_virtual_y_size[game_options_left_arrow->type](game_options_left_arrow)) * 0.5f;
	fn_set_ui_object_x_start[game_options_menu_bar->type](game_options_menu_bar,
		fn_get_ui_object_x_end[game_options_menu_bar->type](game_options_menu_bar));
	fn_set_ui_object_y_start[game_options_menu_bar->type](game_options_menu_bar,
		fn_get_ui_object_y_end[game_options_menu_bar->type](game_options_menu_bar));
	fn_set_ui_object_y_start[game_options_left_arrow->type](game_options_left_arrow,
		fn_get_ui_object_y_end[game_options_menu_bar->type](game_options_menu_bar) + offset);
	fn_set_ui_object_y_start[game_options_right_arrow->type](game_options_right_arrow,
		fn_get_ui_object_y_end[game_options_menu_bar->type](game_options_menu_bar) + offset);
	x = fn_get_ui_object_x_end[game_options_right_arrow->type](game_options_right_arrow) +
		fn_get_ui_object_x_size_end[game_options_right_arrow->type](game_options_right_arrow) + -1.0f;
	fn_set_ui_object_drawable[game_options_left_arrow->type](game_options_left_arrow, 1);
	fn_set_ui_object_drawable[game_options_right_arrow->type](game_options_right_arrow, 1);
	fn_set_ui_object_x_end[game_options_menu_bar->type](game_options_menu_bar, x + virtual_x);
	fn_set_ui_object_y_end[game_options_menu_bar->type](game_options_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	fn_set_ui_object_y_end[game_options_left_arrow->type](game_options_left_arrow,
		fn_get_ui_object_y_end[obj->type](obj) + offset);
	fn_set_ui_object_y_end[game_options_right_arrow->type](game_options_right_arrow,
		fn_get_ui_object_y_end[obj->type](obj) + offset);
	/* source uncertain (docs/uncertain-matches.md): this test compiles to nothing, but gives the original's registers */
	if (!icon)
		x = 0.0f;
	reset_position_time_values(game_options_menu_bar);
	reset_position_time_values(game_options_left_arrow);
	reset_position_time_values(game_options_right_arrow);
}

// FUNCTION: 0x4b5090
void game_options_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	if (get_gameflow_current_ui_module_type() == 13)
		game_options_finish(obj, arg);
	else
		ui_select_sound_effect = 9;
}

// FUNCTION: 0x4b50c0
void game_options_finish(UI_OBJECT *obj, int arg)
{
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x21, game_options.save);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x1e, game_options.gears);
	set_game_flow_ui_module_state(2);
}
