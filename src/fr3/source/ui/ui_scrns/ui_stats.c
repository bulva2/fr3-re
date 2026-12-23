/* \fr3\source\ui\ui_scrns\ui_stats.c: the driver's statistics (UI\STATS.UI): how much of the game is done and what is unlocked.
   File name from its error message; function names are ours, after FR2's screen files. Original range 0x4c3ca0-0x4c41d6. */

#include <debug.h>
#include <safestr.h>
#include <fpu.h>
#include <rgb.h>
#include <gametype.h>
#include <gameflow.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_init.h>

enum DRIVER_STAT_TYPES
{
	DRIVER_STAT_TYPE_INVALID,
	DRIVER_STAT_TYPE_PERCENTAGE_COMPLETE,
	DRIVER_STAT_TYPE_PLAYER,
	DRIVER_STAT_TYPE_RACE_TYPES,
	DRIVER_STAT_TYPE_RATING,
	DRIVER_STAT_TYPE_TRACKS,
	DRIVER_STAT_TYPE_TROPHIES,
	DRIVER_STAT_TYPE_VEHICLES,
	NUM_DRIVER_STAT_TYPES
};

extern int get_current_driver_profile_index(void);
extern wchar_t *get_driver_profile_name(int profile);
extern int get_driver_profile_driver_rating(void);
extern int get_driver_rating_percentage(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a46e0(UI_OBJECT *obj, float *width, float *height);
extern int get_number_of_rewards(int type);
extern int get_number_of_unlocked_rewards(int type);

void initialise_stats_objects(void);
void stats_screen_notify_function(UI_OBJECT *obj, int arg);
void set_stats(void);
void stats_screen_draw_function(UI_OBJECT *obj, int arg);
void set_player_stat(void);
void set_race_types_stat(void);
void set_rating_stat(void);
void set_tracks_stat(void);
void set_trophies_stat(void);
void set_vehicles_stat(void);

wchar_t *driver_stat_type_names[NUM_DRIVER_STAT_TYPES] =
{
	L"DRIVER_STAT_TYPE_INVALID",
	L"DRIVER_STAT_TYPE_PERCENTAGE_COMPLETE",
	L"DRIVER_STAT_TYPE_PLAYER",
	L"DRIVER_STAT_TYPE_RACE_TYPES",
	L"DRIVER_STAT_TYPE_RATING",
	L"DRIVER_STAT_TYPE_TRACKS",
	L"DRIVER_STAT_TYPE_TROPHIES",
	L"DRIVER_STAT_TYPE_VEHICLES"
};

UI_OBJECT *stats_value_objects[NUM_DRIVER_STAT_TYPES];
UI_OBJECT *stats_text_objects[NUM_DRIVER_STAT_TYPES];
float stats_percentage_complete;
UI_OBJECT *stats_screen;

// FUNCTION: 0x4c3ca0
void initialise_ui_stats_screens(void)
{
	stats_screen = get_screen_ui_object(L"UI\\STATS.UI");
	fn_set_ui_object_function[stats_screen->type](stats_screen, stats_screen_notify_function);
	fn_set_ui_object_draw_function[stats_screen->type](stats_screen, stats_screen_draw_function);
	fn_set_ui_object_notify_on[stats_screen->type](stats_screen, 3);
	initialise_stats_objects();
}

// FUNCTION: 0x4c3cf0
void initialise_stats_objects(void)
{
	int type;

	stats_text_objects[DRIVER_STAT_TYPE_INVALID] = 0;
	stats_value_objects[DRIVER_STAT_TYPE_INVALID] = 0;
	for (type = DRIVER_STAT_TYPE_INVALID + 1; type < NUM_DRIVER_STAT_TYPES; type++)
	{
		wchar_t text_name[64];
		wchar_t value_name[64];

		safe_swprintf(text_name, 64, L"%s_TXT", driver_stat_type_names[type]);
		stats_text_objects[type] = get_ui_object(stats_screen, text_name);
		safe_swprintf(value_name, 64, L"%s_VALUE", driver_stat_type_names[type]);
		stats_value_objects[type] = get_ui_object(stats_screen, value_name);
	}
}

// FUNCTION: 0x4c3d90
void stats_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj) == 1)
	{
		stats_percentage_complete = 0.0f;
		set_ui_selected_object(get_ui_object(stats_screen, L"BACK_ICON"));
		func_4a2980(obj, 0x1a2, 0, 1);
		set_stats();
	}
}

// FUNCTION: 0x4c3e00
void set_stats(void)
{
	int type;

	for (type = DRIVER_STAT_TYPE_INVALID + 1; type < NUM_DRIVER_STAT_TYPES; type++)
	{
		switch (type)
		{
			case DRIVER_STAT_TYPE_PERCENTAGE_COMPLETE:
				break;
			case DRIVER_STAT_TYPE_PLAYER:
				set_player_stat();
				break;
			case DRIVER_STAT_TYPE_RACE_TYPES:
				set_race_types_stat();
				break;
			case DRIVER_STAT_TYPE_RATING:
				set_rating_stat();
				break;
			case DRIVER_STAT_TYPE_TRACKS:
				set_tracks_stat();
				break;
			case DRIVER_STAT_TYPE_TROPHIES:
				set_trophies_stat();
				break;
			case DRIVER_STAT_TYPE_VEHICLES:
				set_vehicles_stat();
				break;
			default:
#line 287 "\fr3\source\ui\ui_scrns\ui_stats.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("UI_STATS: Invalid Driver Profile Stat Type %d", type);
				break;
		}
	}
}

// FUNCTION: 0x4c3e70
void stats_screen_draw_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *value = stats_value_objects[DRIVER_STAT_TYPE_PERCENTAGE_COMPLETE];
	float percentage = get_driver_rating_percentage();
	int number;
	float width;
	float x;
	wchar_t text[32];
	float height;
	UI_OBJECT *sign;

	stats_percentage_complete += game_delta_time * percentage / 0.7f;
	stats_percentage_complete = stats_percentage_complete < percentage ? stats_percentage_complete : percentage;
	number = 0;
	float_to_int(stats_percentage_complete, &number);
	safe_swprintf(text, 32, L"%3d", number);
	fn_set_ui_object_text[value->type](value, text);
	width = 0.0f;
	height = 0.0f;
	func_4a46e0(value, &width, &height);
	sign = get_ui_object(stats_screen, L"PERCENTAGE_SIGN");
	fn_set_ui_object_text[sign->type](sign, L"%");
	x = fn_get_ui_object_virtual_x[value->type](value);
	fn_set_ui_object_virtual_x_start[sign->type](sign, x + width);
	fn_set_ui_object_virtual_x_end[sign->type](sign, x + width);
}

// FUNCTION: 0x4c3f80
void set_player_stat(void)
{
	int profile = get_current_driver_profile_index();
	UI_OBJECT *text_obj = stats_text_objects[DRIVER_STAT_TYPE_PLAYER];
	UI_OBJECT *value;
	wchar_t *name;
	wchar_t text[32];

	safe_swprintf(text, 32, L"%s:", get_text(0x48e));
	fn_set_ui_object_text[text_obj->type](text_obj, text);
	value = stats_value_objects[DRIVER_STAT_TYPE_PLAYER];
	name = get_driver_profile_name(profile);
	fn_set_ui_object_text[value->type](value, name);
}

// FUNCTION: 0x4c3ff0
void set_race_types_stat(void)
{
	UI_OBJECT *value = stats_value_objects[DRIVER_STAT_TYPE_RACE_TYPES];
	wchar_t text[32];
	int total = get_number_of_rewards(5) - 1;
	int unlocked = get_number_of_unlocked_rewards(5);

	safe_swprintf(text, 32, L"%d/%d", unlocked, total);
	fn_set_ui_object_text[value->type](value, text);
}

// FUNCTION: 0x4c4050
void set_rating_stat(void)
{
	UI_OBJECT *obj = stats_text_objects[DRIVER_STAT_TYPE_RATING];
	wchar_t text[32];
	int rating;

	safe_swprintf(text, 32, L"%s:", get_text(0x48d));
	fn_set_ui_object_text[obj->type](obj, text);
	obj = stats_value_objects[DRIVER_STAT_TYPE_RATING];
	rating = get_driver_profile_driver_rating();
	if (!rating)
		rating = 1;
	fn_set_ui_object_text_enum[obj->type](obj, driver_rating_info[rating].text_enum);
}

// FUNCTION: 0x4c40d0
void set_tracks_stat(void)
{
	UI_OBJECT *value = stats_value_objects[DRIVER_STAT_TYPE_TRACKS];
	wchar_t text[32];
	int total = get_number_of_rewards(11);
	int unlocked = get_number_of_unlocked_rewards(11);

	safe_swprintf(text, 32, L"%d/%d", unlocked, total);
	fn_set_ui_object_text[value->type](value, text);
}

// FUNCTION: 0x4c4120
void set_trophies_stat(void)
{
	UI_OBJECT *value = stats_value_objects[DRIVER_STAT_TYPE_TROPHIES];
	wchar_t text[32];
	int total = get_number_of_rewards(12) - 2;
	int unlocked = get_number_of_unlocked_rewards(12);

	safe_swprintf(text, 32, L"%d/%d", unlocked, total);
	fn_set_ui_object_text[value->type](value, text);
}

// FUNCTION: 0x4c4180
void set_vehicles_stat(void)
{
	UI_OBJECT *value = stats_value_objects[DRIVER_STAT_TYPE_VEHICLES];
	wchar_t text[32];
	int total = get_number_of_rewards(1);
	int unlocked = get_number_of_unlocked_rewards(1);

	safe_swprintf(text, 32, L"%d/%d", unlocked, total);
	fn_set_ui_object_text[value->type](value, text);
}

// FUNCTION: 0x4c41d0
UI_OBJECT *get_ui_stats_screen(void)
{
	return stats_screen;
}
