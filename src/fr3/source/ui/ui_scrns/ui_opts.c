/* \fr3\source\ui\ui_scrns\ui_opts.c: the settings (options) menu (UI\OPTS.UI), also shown over a paused race, when only the
   sound and display buttons are left. Names from FR2 and ours. Original range 0x4bc020-0x4bc914. */

#include <debug.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_funcs.h>

#define NUM_OPTIONS_BUTTONS 6

/* the buttons' item numbers */
#define OPTION_TYPE_AUDIO 1
#define OPTION_TYPE_CONTROLS 3
#define OPTION_TYPE_CREDITS 4
#define OPTION_TYPE_DISPLAY 5
#define OPTION_TYPE_GAME 6

typedef struct
{
	float x;
	float y;
} OPTIONS_BUTTON_POSITION;

extern int get_gameflow_number_of_players(void);
extern int get_player_race_running(void);

void options_screen_notify_function(UI_OBJECT *obj, int arg);
void options_button_highlighted_function(UI_OBJECT *obj, int arg);
void options_select_function(UI_OBJECT *obj, int arg);
void set_options_screen_layout(void);
void store_options_button_positions(void);

UI_OBJECT *ui_options_screen = 0;
UI_OBJECT *options_menu_bar = 0;
int options_current_button = 0;
OPTIONS_BUTTON_POSITION options_in_game_position[2];			/* of buttons 2 and 3 */
OPTIONS_BUTTON_POSITION options_position[2];
UI_OBJECT *options_button[NUM_OPTIONS_BUTTONS];

// FUNCTION: 0x4bc020
void initialise_ui_options_screens(void)
{
	int i;

	options_current_button = 1;
	ui_options_screen = get_screen_ui_object(L"UI\\OPTS.UI");
	fn_set_ui_object_function[ui_options_screen->type](ui_options_screen, options_screen_notify_function);
	fn_set_ui_object_notify_on[ui_options_screen->type](ui_options_screen, 3);
	options_menu_bar = get_ui_object(ui_options_screen, L"MENUBAR");
	options_button[1] = get_ui_object(ui_options_screen, L"BUTTON1");
	options_button[2] = get_ui_object(ui_options_screen, L"BUTTON2");
	options_button[3] = get_ui_object(ui_options_screen, L"BUTTON3");
	options_button[4] = get_ui_object(ui_options_screen, L"BUTTON4");
	options_button[5] = get_ui_object(ui_options_screen, L"BUTTON5");
	for (i = 1; i < NUM_OPTIONS_BUTTONS; i++)
	{
		if (options_button[i])
		{
			switch (i)
			{
				case 0:
					break;
				case 5:
					fn_set_ui_object_item_number[options_button[i]->type](options_button[i], OPTION_TYPE_CREDITS);
					break;
				case 2:
					fn_set_ui_object_item_number[options_button[i]->type](options_button[i], OPTION_TYPE_AUDIO);
					break;
				case 3:
					fn_set_ui_object_item_number[options_button[i]->type](options_button[i], OPTION_TYPE_DISPLAY);
					break;
				case 4:
					fn_set_ui_object_item_number[options_button[i]->type](options_button[i], OPTION_TYPE_CONTROLS);
					break;
				case 1:
					fn_set_ui_object_item_number[options_button[i]->type](options_button[i], OPTION_TYPE_GAME);
					break;
				default:
#line 119 "\fr3\source\ui\ui_scrns\ui_opts.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case in ui_options");
					break;
			}
			fn_set_ui_object_drawable[options_button[i]->type](options_button[i], 1);
			fn_set_ui_object_function[options_button[i]->type](options_button[i], options_select_function);
			fn_set_ui_object_highlighted_function[options_button[i]->type](options_button[i], options_button_highlighted_function);
		}
	}
	store_options_button_positions();
}

// FUNCTION: 0x4bc1d0
void options_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	set_options_screen_layout();
	set_ui_selected_object(options_button[options_current_button]);
	if (!get_player_race_running())
		initialise_screen(obj, 0x1ae, 1, 1);
	set_ui_selected_object(options_button[options_current_button]);
}

// FUNCTION: 0x4bc230
UI_OBJECT *get_ui_options_screen(void)
{
	return ui_options_screen;
}

// FUNCTION: 0x4bc240
void options_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int i;

	if (arg)
		return;
	fn_get_ui_object_item_number[obj->type](obj);
	for (i = 1; i < NUM_OPTIONS_BUTTONS; i++)
	{
		if (obj == options_button[i])
		{
			options_current_button = i;
			break;
		}
	}
	fn_set_ui_object_x_start[options_menu_bar->type](options_menu_bar,
		fn_get_ui_object_x_end[options_menu_bar->type](options_menu_bar));
	fn_set_ui_object_y_start[options_menu_bar->type](options_menu_bar,
		fn_get_ui_object_y_end[options_menu_bar->type](options_menu_bar));
	fn_set_ui_object_x_end[options_menu_bar->type](options_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[options_menu_bar->type](options_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(options_menu_bar);
}

// FUNCTION: 0x4bc340
void options_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x30, type);
	if (!get_player_race_running())
		start_screen_select_animation(ui_options_screen);
	else
		set_game_flow_ui_module_state(2);
	switch (type)
	{
		case OPTION_TYPE_AUDIO:
			play_application_direct_speech(0xac);
			break;
		case OPTION_TYPE_CONTROLS:
			play_application_direct_speech(0xb2);
			break;
		case OPTION_TYPE_CREDITS:
			play_application_direct_speech(0xb3);
			break;
		case OPTION_TYPE_DISPLAY:
			play_application_direct_speech(0xb4);
			break;
		case OPTION_TYPE_GAME:
			play_application_direct_speech(0xb8);
			break;
		default:
#line 388 "\fr3\source\ui\ui_scrns\ui_opts.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("illegal gameflow_option_type %d", type);
			break;
	}
}

// FUNCTION: 0x4bc3f0
void set_options_screen_layout(void)
{
	UI_OBJECT *title;
	UI_OBJECT *strip;
	UI_OBJECT *back_icon;
	UI_OBJECT *back_text;
	int i;
	float x;

	initialise_screen(ui_options_screen, 0x1ae, 1, 1);
	title = get_ui_object(ui_options_screen, L"TITLE");
	strip = get_ui_object(ui_options_screen, L"IN_GAME_DARK_STRIP");
	back_icon = get_ui_object(ui_options_screen, L"BACK_ICON");
	back_text = get_ui_object(ui_options_screen, L"BACK_TEXT");
	if (get_player_race_running())
	{
		fn_set_ui_object_clear[ui_options_screen->type](ui_options_screen, 1);
		fn_set_ui_object_texture_graphic_enum[ui_options_screen->type](ui_options_screen, 0);
		fn_set_ui_object_drawable[title->type](title, 0);
		fn_set_ui_object_drawable[strip->type](strip, 1);
		fn_set_ui_object_disabled[options_button[1]->type](options_button[1], 1);
		fn_set_ui_object_drawable[options_button[1]->type](options_button[1], 0);
		fn_set_ui_object_disabled[options_button[4]->type](options_button[4], 1);
		fn_set_ui_object_drawable[options_button[4]->type](options_button[4], 0);
		fn_set_ui_object_disabled[options_button[5]->type](options_button[5], 1);
		fn_set_ui_object_drawable[options_button[5]->type](options_button[5], 0);
		fn_set_ui_object_font_colour[options_button[2]->type](options_button[2], 0x9b, 0x9b, 0x9b, 0xff);
		fn_set_ui_object_highlighted_font_colour[options_button[2]->type](options_button[2], 0xce, 0xce, 0xce, 0xff);
		x = options_in_game_position[0].x + 1.0f;
		fn_set_ui_object_virtual_x_start[options_button[2]->type](options_button[2], x);
		fn_set_ui_object_virtual_x_end[options_button[2]->type](options_button[2], options_in_game_position[0].x);
		fn_set_ui_object_virtual_y[options_button[2]->type](options_button[2], options_in_game_position[0].y);
		fn_set_ui_object_font_colour[options_button[3]->type](options_button[3], 0x9b, 0x9b, 0x9b, 0xff);
		fn_set_ui_object_highlighted_font_colour[options_button[3]->type](options_button[3], 0xce, 0xce, 0xce, 0xff);
		x = options_in_game_position[1].x + 1.0f;
		fn_set_ui_object_virtual_x_start[options_button[3]->type](options_button[3], x);
		fn_set_ui_object_virtual_x_end[options_button[3]->type](options_button[3], options_in_game_position[1].x);
		fn_set_ui_object_virtual_y[options_button[3]->type](options_button[3], options_in_game_position[1].y);
		if (options_current_button == 1 || options_current_button == 4 || options_current_button == 5)
			options_current_button = 2;
		if (get_gameflow_number_of_players() > 1)
		{
			fn_set_ui_object_font_colour[options_button[3]->type](options_button[3], ui_disabled_colour.r, ui_disabled_colour.g,
				ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_disabled[options_button[3]->type](options_button[3], 1);
			if (options_current_button == 3)
				options_current_button = 2;
		}
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.681263f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.664565f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0xcc, 0xcc, 0xcc, 0xff);
	}
	else
	{
		fn_set_ui_object_clear[ui_options_screen->type](ui_options_screen, 0);
		fn_set_ui_object_texture_graphic_enum[ui_options_screen->type](ui_options_screen,
			get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\BKGNDS\\49.PSD"));
		fn_set_ui_object_drawable[title->type](title, 1);
		fn_set_ui_object_drawable[strip->type](strip, 0);
		for (i = 1; i < NUM_OPTIONS_BUTTONS; i++)
		{
			fn_set_ui_object_font_colour[options_button[i]->type](options_button[i], ui_text_colour.r, ui_text_colour.g,
				ui_text_colour.b, ui_text_colour.a);
			fn_set_ui_object_highlighted_font_colour[options_button[i]->type](options_button[i], ui_black_colour.r,
				ui_black_colour.g, ui_black_colour.b, ui_black_colour.a);
			fn_set_ui_object_disabled[options_button[i]->type](options_button[i], 0);
			fn_set_ui_object_drawable[options_button[i]->type](options_button[i], 1);
		}
		x = options_position[0].x + 1.0f;
		fn_set_ui_object_virtual_x_start[options_button[2]->type](options_button[2], x);
		fn_set_ui_object_virtual_x_end[options_button[2]->type](options_button[2], options_position[0].x);
		fn_set_ui_object_virtual_y[options_button[2]->type](options_button[2], options_position[0].y);
		x = options_position[1].x + 1.0f;
		fn_set_ui_object_virtual_x_start[options_button[3]->type](options_button[3], x);
		fn_set_ui_object_virtual_x_end[options_button[3]->type](options_button[3], options_position[1].x);
		fn_set_ui_object_virtual_y[options_button[3]->type](options_button[3], options_position[1].y);
		fn_set_ui_object_virtual_y[back_icon->type](back_icon, 0.87083f);
		fn_set_ui_object_virtual_y[back_text->type](back_text, 0.847917f);
		fn_set_ui_object_font_colour[back_text->type](back_text, 0, 0, 0, 0xff);
	}
}

// FUNCTION: 0x4bc890
void store_options_button_positions(void)
{
	options_position[0].x = fn_get_ui_object_virtual_x_end[options_button[2]->type](options_button[2]);
	options_position[0].y = fn_get_ui_object_virtual_y[options_button[2]->type](options_button[2]);
	options_position[1].x = fn_get_ui_object_virtual_x_end[options_button[3]->type](options_button[3]);
	options_position[1].y = fn_get_ui_object_virtual_y[options_button[3]->type](options_button[3]);
	options_in_game_position[0].x = 0.390625f;
	options_in_game_position[0].y = 0.458252f;
	options_in_game_position[1].x = 0.350098f;
	options_in_game_position[1].y = 0.512451f;
}
