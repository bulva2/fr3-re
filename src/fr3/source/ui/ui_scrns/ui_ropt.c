/* \fr3\source\ui\ui_scrns\ui_ropt.c: the race options screen (UI\ROPT.UI): laps, opponents, field, difficulty and catch up,
   changed with the arrows, then RACE hands them to the game flow. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <linklist.h>
#include <snd_init.h>
#include <as_spch.h>
#include <gf_extrn.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_scrns.h>
#include <ui_init.h>

#define NUM_RACE_OPTIONS 6
#define RACE_OPTION_LAPS 1
#define RACE_OPTION_OPPONENTS 2
#define RACE_OPTION_FIELD 3
#define RACE_OPTION_DIFFICULTY 4
#define RACE_OPTION_CATCH_UP 5

/* the race's game mode, from the game flow */
typedef struct
{
	char unknown[0x40];
	int type;
	char unknown_44[0xc];
	int maximum_laps;
} RACE_MODE;

typedef struct
{
	char unknown[0x30];
	int game_type;
} RACE_SETUP;

typedef struct
{
	int maximum_opponents;
	int laps;
	int field;
	int catch_up;
	int difficulty;
	int opponents;
	int minimum_opponents;
} RACE_OPTIONS;

extern int get_current_driver_profile_index(void);
extern RACE_SETUP *func_49c500(void);
extern int func_49c610(void);
extern LINKED_LIST_ELEMENT *func_49c750(void);
extern void set_driver_profile_multiplayer_catchup_flag(int profile, int value);
extern unsigned char get_driver_profile_multiplayer_catchup_flag(int profile);
extern int get_game_skill_level(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a3190(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

void race_options_screen_notify_function(UI_OBJECT *obj, int arg);
void race_options_update(void);
void race_options_highlighted_function(UI_OBJECT *obj, int arg);
void race_options_select_function(UI_OBJECT *obj, int arg);

wchar_t *race_option_names[NUM_RACE_OPTIONS] = {L"Invalid", L"LAPS", L"OPPS", L"FIELD", L"DIFF", L"CATCH_UP_BUTTON"};
UI_OBJECT *race_options_left_arrow = 0;
UI_OBJECT *race_options_right_arrow = 0;
UI_OBJECT *race_options_menu_bar = 0;
UI_OBJECT *race_options_screen = 0;
RACE_MODE *race_options_mode = 0;
UI_OBJECT *race_option_values[NUM_RACE_OPTIONS];
UI_OBJECT *race_option_buttons[NUM_RACE_OPTIONS];
UI_OBJECT *race_options_race_button;
RACE_OPTIONS race_options;

// FUNCTION: 0x4c2870
void initialise_ui_race_options_screens(void)
{
	int i;
	wchar_t text[32];

	race_options.field = 1;
	race_options.difficulty = 0;
	race_options_screen = get_screen_ui_object(L"UI\\ROPT.UI");
	fn_set_ui_object_function[race_options_screen->type](race_options_screen, race_options_screen_notify_function);
	fn_set_ui_object_notify_on[race_options_screen->type](race_options_screen, 3);
	race_options_menu_bar = get_ui_object(race_options_screen, L"MENUBAR");
	race_options_left_arrow = get_ui_object(race_options_screen, L"LEFTARROW");
	race_options_right_arrow = get_ui_object(race_options_screen, L"RIGHTARROW");
	race_options_race_button = get_ui_object(race_options_screen, L"RACE");
	fn_set_ui_object_function[race_options_race_button->type](race_options_race_button, race_options_select_function);
	fn_set_ui_object_highlighted_function[race_options_race_button->type](race_options_race_button,
		race_options_highlighted_function);
	fn_set_ui_object_font_colour_start[race_options_race_button->type](race_options_race_button, 0xd8, 0xea, 0xf2, 0xa4);
	fn_set_ui_object_font_colour_end[race_options_race_button->type](race_options_race_button, 0xd8, 0xea, 0xf2, 0xff);
	for (i = 1; i < NUM_RACE_OPTIONS; i++)
	{
		race_option_buttons[i] = get_ui_object(race_options_screen, race_option_names[i]);
		safe_swprintf(text, 32, L"%s%s", race_option_names[i], L"NUMBER");
		race_option_values[i] = get_ui_object(race_options_screen, text);
		if (race_option_buttons[i])
		{
			fn_set_ui_object_item_number[race_option_buttons[i]->type](race_option_buttons[i], i);
			fn_set_ui_object_function[race_option_buttons[i]->type](race_option_buttons[i], race_options_select_function);
			fn_set_ui_object_highlighted_function[race_option_buttons[i]->type](race_option_buttons[i],
				race_options_highlighted_function);
		}
	}
}

// FUNCTION: 0x4c2a20
void race_options_screen_notify_function(UI_OBJECT *obj, int arg)
{
	RACE_MODE *mode;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	mode = (RACE_MODE *)(func_49c750() + 1);
	if (mode != race_options_mode)
	{
		race_options_mode = mode;
		race_options.laps = 3;
		race_options.opponents = 5;
	}
	race_options.difficulty = get_game_skill_level();
	get_min_max_ai_drivers_for_race(&race_options.minimum_opponents, &race_options.maximum_opponents);
	race_options.opponents = race_options.opponents < race_options.minimum_opponents ? race_options.minimum_opponents :
		race_options.opponents > race_options.maximum_opponents ? race_options.maximum_opponents : race_options.opponents;
	if (race_options_mode->type == 8)
	{
		if (func_49c610() == 3)
			race_options.opponents = 0;
		else
			race_options.opponents = 3;
	}
	race_options.laps = race_options.laps < 1 ? 1 : race_options.laps > race_options_mode->maximum_laps ?
		race_options_mode->maximum_laps : race_options.laps;
	set_ui_selected_object(race_options_race_button);
	func_4a2980(obj, 0x1ba, 1, 1);
	{
		int game_type = func_49c610();

		race_options.catch_up = get_driver_profile_multiplayer_catchup_flag(get_current_driver_profile_index());
		if (game_type == 3)
		{
			fn_set_ui_object_drawable[race_option_buttons[RACE_OPTION_CATCH_UP]->type](race_option_buttons[RACE_OPTION_CATCH_UP], 1);
			fn_set_ui_object_drawable[race_option_values[RACE_OPTION_CATCH_UP]->type](race_option_values[RACE_OPTION_CATCH_UP], 1);
		}
		else
		{
			fn_set_ui_object_drawable[race_option_buttons[RACE_OPTION_CATCH_UP]->type](race_option_buttons[RACE_OPTION_CATCH_UP], 0);
			fn_set_ui_object_drawable[race_option_values[RACE_OPTION_CATCH_UP]->type](race_option_values[RACE_OPTION_CATCH_UP], 0);
		}
	}
	race_options_update();
}

// FUNCTION: 0x4c2bb0
UI_OBJECT *get_ui_race_options_screen(void)
{
	return race_options_screen;
}

// FUNCTION: 0x4c2c30
void race_options_update(void)
{
	int i;
	int game_type;
	int mode;
	wchar_t text[32];

	game_type = func_49c500()->game_type;
	mode = func_49c610();
	for (i = 1; i < NUM_RACE_OPTIONS; i++)
	{
		int disabled = 1;

		switch (i)
		{
			case RACE_OPTION_LAPS:
				safe_swprintf(text, 32, L"%d", race_options.laps);
				switch (game_type)
				{
					case 1:
					case 2:
					case 7:
					case 11:
						disabled = 0;
						break;
					case 4:
					case 6:
						safe_swprintf(text, 32, get_text(0x2b7));
						break;
				}
				break;
			case RACE_OPTION_OPPONENTS:
				safe_swprintf(text, 32, L"%d", race_options.opponents);
				switch (game_type)
				{
					case 1:
					case 2:
						disabled = 0;
						break;
					case 4:
					case 9:
					case 10:
					case 11:
						safe_swprintf(text, 32, get_text(0x2b7));
						break;
					case 5:
						safe_swprintf(text, 32, L"6");
						break;
				}
				break;
			case RACE_OPTION_FIELD:
				if (!race_options.opponents)
					safe_swprintf(text, 32, get_text(0x2b7));
				else if (race_options.field == 1)
					safe_swprintf(text, 32, get_text(0x192));
				else
					safe_swprintf(text, 32, get_text(0x193));
				if (!race_options.opponents)
					disabled = 1;
				else if (game_type == 1 || game_type == 3 || game_type == 5 || game_type == 6 || game_type == 7 || game_type == 4 ||
						game_type == 2 || game_type == 8)
					disabled = 0;
				switch (game_type)
				{
					case 9:
					case 10:
					case 11:
						safe_swprintf(text, 32, get_text(0x2b7));
						break;
				}
				break;
			case RACE_OPTION_DIFFICULTY:
				if ((!race_options.opponents && game_type == 1) || (mode == 3 && game_type == 8))
					safe_swprintf(text, 32, get_text(0x2b7));
				else
				{
					switch (race_options.difficulty)
					{
						case 1:
							safe_swprintf(text, 32, get_text(0x10d));
							break;
						case 2:
							safe_swprintf(text, 32, get_text(0x10f));
							break;
						case 3:
							safe_swprintf(text, 32, get_text(0x10e));
							break;
						default:
#line 426 "\fr3\source\ui\ui_scrns\ui_ropt.c"
							set_error_location(__FILE__, __LINE__, 0);
							error_printf("invalid skill level to get text for %d", race_options.difficulty);
							break;
					}
					disabled = 0;
				}
				break;
			case RACE_OPTION_CATCH_UP:
				if (race_options.catch_up == 1)
					safe_swprintf(text, 32, get_text(0x2ba));
				else
					safe_swprintf(text, 32, get_text(0x2b8));
				disabled = 0;
				break;
			case 0:
			default:
#line 455 "\fr3\source\ui\ui_scrns\ui_ropt.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("unhandled button id");
				break;
		}
		fn_set_ui_object_text[race_option_values[i]->type](race_option_values[i], text);
		if (disabled)
		{
			fn_set_ui_object_font_colour[race_option_buttons[i]->type](race_option_buttons[i], ui_disabled_colour.r, ui_disabled_colour.g,
				ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_disabled[race_option_buttons[i]->type](race_option_buttons[i], 1);
		}
		else
		{
			fn_set_ui_object_font_colour[race_option_buttons[i]->type](race_option_buttons[i], ui_text_colour.r, ui_text_colour.g,
				ui_text_colour.b, ui_text_colour.a);
			fn_set_ui_object_disabled[race_option_buttons[i]->type](race_option_buttons[i], 0);
		}
		func_4a2fd0(race_option_values[i], race_option_buttons[i]);
		if (get_ui_selected_object() == race_option_buttons[i])
		{
			float x = fn_get_ui_object_x_end[race_options_right_arrow->type](race_options_right_arrow);

			func_4a3190(race_option_values[i], race_options_left_arrow, race_options_right_arrow);
			fn_set_ui_object_x_start[race_options_right_arrow->type](race_options_right_arrow, x);
		}
	}
}

// FUNCTION: 0x4c2ff0
void race_options_highlighted_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	if (obj != race_options_race_button && arg)
	{
		int *direction = (int *)arg;

		if (*direction == 3 || *direction == 2)
		{
			switch (item)
			{
				case RACE_OPTION_LAPS:
					if (*direction == 3)
					{
						if (race_options.laps < race_options_mode->maximum_laps)
							play_application_2d_sound_effect(8);
						race_options.laps++;
					}
					else if (*direction == 2)
					{
						if (race_options.laps > 1)
							play_application_2d_sound_effect(8);
						race_options.laps--;
					}
					race_options.laps = race_options.laps < 1 ? 1 : race_options.laps > race_options_mode->maximum_laps ?
						race_options_mode->maximum_laps : race_options.laps;
					break;
				case RACE_OPTION_OPPONENTS:
					if (*direction == 3)
					{
						if (race_options.opponents < race_options.maximum_opponents)
							play_application_2d_sound_effect(8);
						race_options.opponents++;
					}
					else if (*direction == 2)
					{
						if (race_options.opponents > race_options.minimum_opponents)
							play_application_2d_sound_effect(8);
						race_options.opponents--;
					}
					race_options.opponents = race_options.opponents < race_options.minimum_opponents ?
						race_options.minimum_opponents : race_options.opponents > race_options.maximum_opponents ?
						race_options.maximum_opponents : race_options.opponents;
					break;
				case RACE_OPTION_FIELD:
					if (*direction == 3)
						race_options.field++;
					else if (*direction == 2)
						race_options.field--;
					if (race_options.field >= 3)
						race_options.field = 1;
					else if (race_options.field <= 0)
						race_options.field = 2;
					play_application_2d_sound_effect(8);
					break;
				case RACE_OPTION_DIFFICULTY:
					if (*direction == 3)
						race_options.difficulty++;
					else if (*direction == 2)
						race_options.difficulty--;
					if (race_options.difficulty >= 4)
						race_options.difficulty = 1;
					else if (race_options.difficulty <= 0)
						race_options.difficulty = 3;
					play_application_2d_sound_effect(8);
					break;
				case RACE_OPTION_CATCH_UP:
					if (*direction == 3)
						race_options.catch_up++;
					else if (*direction == 2)
						race_options.catch_up--;
					if (race_options.catch_up > 1)
						race_options.catch_up = 0;
					else if (race_options.catch_up < 0)
						race_options.catch_up = 1;
					play_application_2d_sound_effect(8);
					break;
				case 0:
				default:
#line 662 "\fr3\source\ui\ui_scrns\ui_ropt.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled button id");
					break;
			}
		}
	}
	race_options_update();
	if (obj == race_options_race_button)
		func_4a3da0(race_options_screen, obj, 0, 0, 0);
	else
		func_4a3da0(race_options_screen, race_option_values[item], 1, 1, 1);
}

// FUNCTION: 0x4c32b0
void race_options_select_function(UI_OBJECT *obj, int arg)
{
	if (obj == race_options_race_button)
	{
		if (func_49c610() == 3)
			set_driver_profile_multiplayer_catchup_flag(get_current_driver_profile_index(), (unsigned char)race_options.catch_up);
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x34, race_options.laps);
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x35, race_options.opponents);
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x36, race_options.field);
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x1c, race_options.difficulty);
		play_application_direct_speech(0xca);
		func_4a36b0(race_options_screen);
	}
	else
	{
		reset_ui_object(obj);
		ui_select_sound_effect = 0x10;
		set_ui_selected_object(race_options_race_button);
	}
}
