/* \fr3\source\ui\ui_scrns\ui_dhsc.c: the driver's high scores (UI\DHSC.UI): the longest jump, drift and wheel spin, and the best
   times of a track for a group of cars, both chosen with left and right. File name from its error messages; names are ours.
   Original range 0x4cf260-0x4cff5a. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <colour.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>

#define NUM_SKILLS 4
#define NUM_POSITIONS 5
#define NUM_BUTTONS 2
#define BUTTON_CAR_TYPE 0
#define BUTTON_TRACK 1
#define SKILL_WHEEL_SPIN 3
#define LINE_THICKNESS 0.001041f
#define FEET_PER_METRE 3.28084f

extern LINKED_LIST *get_track_database(void);
extern int get_number_of_items_in_track_database(void);
extern wchar_t *get_time_wstring(float source_time, wchar_t *buffer);
extern void func_419590(float x1, float y1, float x2, float y2, RGB_COLOUR colour, float thickness);
extern float get_driver_profile_best_drifting_distance(void);
extern float get_driver_profile_best_wheel_spin_time(void);
extern float get_driver_profile_best_air_distance(void);
extern int get_driver_profile_speed_units(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2fd0(UI_OBJECT *value, UI_OBJECT *button);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern LINKED_LIST_ELEMENT *func_4a4a60(LINKED_LIST *linked_list, int index);
extern void func_4a4b40(UI_OBJECT **objects, float *lines);
extern void func_4a4be0(UI_OBJECT *obj);

void driver_highscores_notify_function(UI_OBJECT *obj, int arg);
void driver_highscores_highlighted_function(UI_OBJECT *obj, int arg);
void driver_highscores_select_function(UI_OBJECT *obj, int arg);
void set_driver_highscores_positions(void);
void hide_driver_highscores_number(void);
void reset_driver_highscores_values(void);
void update_driver_highscores_skills(void);
void decrease_driver_highscores_value(UI_OBJECT *obj);
void increase_driver_highscores_value(UI_OBJECT *obj);
void update_driver_highscores_value(UI_OBJECT *obj);
void update_driver_highscores_table(void);
void set_driver_highscores_entry(int i, HIGHSCORE_ITEM *item);
void clear_driver_highscores_entry(int i);
void set_driver_highscores_titles_drawable(int drawable);
void set_driver_highscores_entry_drawable(int i, int drawable);
void driver_highscores_time_function(UI_OBJECT *obj, int arg);
void hide_driver_highscores_table(void);
void driver_highscores_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *driver_highscores_screen = 0;
UI_OBJECT *driver_highscores_skill[NUM_SKILLS];
float driver_highscores_record_lines[4];
UI_OBJECT *driver_highscores_button[NUM_BUTTONS];
UI_OBJECT *driver_highscores_entries[NUM_POSITIONS + 1];
UI_OBJECT *driver_highscores_button_values[NUM_BUTTONS];
float driver_highscores_entry_lines[6];

// FUNCTION: 0x4cf270
void initialise_ui_driver_highscores_screens(void)
{
	UI_OBJECT *obj;

	driver_highscores_screen = get_screen_ui_object(L"UI\\DHSC.UI");
	fn_set_ui_object_function[driver_highscores_screen->type](driver_highscores_screen, driver_highscores_notify_function);
	set_driver_highscores_positions();
	obj = get_ui_object(driver_highscores_screen, L"LINE_PLOTER");
	fn_set_ui_object_draw_function[obj->type](obj, driver_highscores_draw_function);
	driver_highscores_button[BUTTON_CAR_TYPE] = get_ui_object(driver_highscores_screen, L"CAR_TYPE_BUTTON");
	fn_set_ui_object_highlighted_function[driver_highscores_button[BUTTON_CAR_TYPE]->type](driver_highscores_button[BUTTON_CAR_TYPE],
		driver_highscores_highlighted_function);
	fn_set_ui_object_function[driver_highscores_button[BUTTON_CAR_TYPE]->type](driver_highscores_button[BUTTON_CAR_TYPE], driver_highscores_select_function);
	driver_highscores_button[BUTTON_TRACK] = get_ui_object(driver_highscores_screen, L"TRACK_TYPE_BUTTON");
	fn_set_ui_object_highlighted_function[driver_highscores_button[BUTTON_TRACK]->type](driver_highscores_button[BUTTON_TRACK],
		driver_highscores_highlighted_function);
	fn_set_ui_object_function[driver_highscores_button[BUTTON_TRACK]->type](driver_highscores_button[BUTTON_TRACK],
		driver_highscores_select_function);
	driver_highscores_button_values[BUTTON_CAR_TYPE] = get_ui_object(driver_highscores_screen, L"CAR_TYPE_VALUE");
	driver_highscores_button_values[BUTTON_TRACK] = get_ui_object(driver_highscores_screen, L"TRACK_TYPE_VALUE");
	hide_driver_highscores_number();
}

// FUNCTION: 0x4cf350
UI_OBJECT *get_ui_driver_highscores_screen(void)
{
	return driver_highscores_screen;
}

// FUNCTION: 0x4cf360
void driver_highscores_notify_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *titles;
	UI_OBJECT *title;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	reset_driver_highscores_values();
	set_ui_selected_object(driver_highscores_button[BUTTON_TRACK]);
	func_4a2980(driver_highscores_screen, 0x12e, 1, 1);
	set_ui_selected_object(driver_highscores_button[BUTTON_TRACK]);
	update_driver_highscores_skills();
	hide_driver_highscores_table();
	titles = get_ui_object(driver_highscores_screen, L"INFO_BAR_TYPE_2");
	title = get_ui_object(titles, L"DRIVER_NAME");
	fn_set_ui_object_text[title->type](title, get_text(0x2ae));
	title = get_ui_object(titles, L"VEHICLE_NAME");
	fn_set_ui_object_text[title->type](title, get_text(0x2ab));
	title = get_ui_object(titles, L"RECORD_VALUE");
	fn_set_ui_object_text[title->type](title, get_text(0x2b1));
}

// FUNCTION: 0x4cf430
void driver_highscores_highlighted_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *value;

	func_4a2fd0(driver_highscores_button_values[BUTTON_CAR_TYPE], driver_highscores_button[BUTTON_CAR_TYPE]);
	func_4a2fd0(driver_highscores_button_values[BUTTON_TRACK], driver_highscores_button[BUTTON_TRACK]);
	value = 0;
	if (obj == driver_highscores_button[BUTTON_CAR_TYPE])
		value = driver_highscores_button_values[BUTTON_CAR_TYPE];
	else if (obj == driver_highscores_button[BUTTON_TRACK])
		value = driver_highscores_button_values[BUTTON_TRACK];
	else
	{
#line 222 "\fr3\source\ui\ui_scrns\ui_dhsc.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_dhscore.c : not a valid button");
	}
	if (arg)
	{
		int direction = *(int *)arg;			/* 2 left, 3 right */

		if (direction == 2)
		{
			decrease_driver_highscores_value(value);
			update_driver_highscores_table();
		}
		if (direction == 3)
		{
			increase_driver_highscores_value(value);
			update_driver_highscores_table();
		}
	}
	func_4a3da0(driver_highscores_screen, value, 1, 1, 1);
}

// FUNCTION: 0x4cf4e0
void driver_highscores_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
}

// FUNCTION: 0x4cf4f0
void set_driver_highscores_positions(void)
{
	UI_OBJECT *background;
	UI_OBJECT *list[NUM_POSITIONS + 1];
	wchar_t id[128];
	int i;
	float x;
	float y;
	float width;
	float height;
	float x2;
	float y2;
	float width2;
	float height2;

	background = get_ui_object(driver_highscores_screen, L"SKILL_BAR_BACKGROUND");
	list[0] = driver_highscores_skill[1] = get_ui_object(driver_highscores_screen, L"BIG_AIR_INFO");
	list[1] = driver_highscores_skill[2] = get_ui_object(driver_highscores_screen, L"DRIFT_INFO");
	list[2] = driver_highscores_skill[SKILL_WHEEL_SPIN] = get_ui_object(driver_highscores_screen, L"WHEEL_SPIN_INFO");
	list[3] = 0;
	driver_highscores_record_lines[2] = -1.0f;
	func_4a4b40(list, driver_highscores_record_lines);
	x = fn_get_ui_object_virtual_x_end[list[0]->type](list[0]);
	y = fn_get_ui_object_virtual_y_end[list[0]->type](list[0]);
	height = fn_get_ui_object_virtual_y_end[list[2]->type](list[2]) + fn_get_ui_object_virtual_y_size[list[2]->type](list[2]) - y;
	width = fn_get_ui_object_virtual_x_size[list[0]->type](list[0]);
	fn_set_ui_object_virtual_x[background->type](background, x);
	fn_set_ui_object_virtual_y[background->type](background, y);
	fn_set_ui_object_virtual_x_size[background->type](background, width);
	fn_set_ui_object_virtual_y_size[background->type](background, height);
	for (i = 0; i < NUM_POSITIONS; i++)
	{
		safe_swprintf(id, 128, L"HSCORE_POS_%d", i + 1);
		list[i] = driver_highscores_entries[i] = get_ui_object(driver_highscores_screen, id);
	}
	list[NUM_POSITIONS] = 0;
	driver_highscores_entry_lines[4] = -1.0f;
	func_4a4b40(list, driver_highscores_entry_lines);
	background = get_ui_object(driver_highscores_screen, L"HSC_TABLE_BACKGROUND");
	x2 = fn_get_ui_object_virtual_x_end[list[0]->type](list[0]);
	y2 = fn_get_ui_object_virtual_y_end[list[0]->type](list[0]);
	height2 = fn_get_ui_object_virtual_y_end[list[4]->type](list[4]) + fn_get_ui_object_virtual_y_size[list[4]->type](list[4]) - y2;
	width2 = fn_get_ui_object_virtual_x_size[list[0]->type](list[0]);
	fn_set_ui_object_virtual_x[background->type](background, x2);
	fn_set_ui_object_virtual_y[background->type](background, y2);
	fn_set_ui_object_virtual_x_size[background->type](background, width2);
	fn_set_ui_object_virtual_y_size[background->type](background, height2);
}

// FUNCTION: 0x4cf700
void hide_driver_highscores_number(void)
{
	UI_OBJECT *number = get_ui_object(get_ui_object(driver_highscores_screen, L"INFO_BAR_TYPE_2"), L"NUMBER");

	fn_set_ui_object_drawable[number->type](number, 0);
}

// FUNCTION: 0x4cf730
void reset_driver_highscores_values(void)
{
	fn_set_ui_object_item_number[driver_highscores_button_values[BUTTON_CAR_TYPE]->type](driver_highscores_button_values[BUTTON_CAR_TYPE], 1);
	update_driver_highscores_value(driver_highscores_button_values[BUTTON_CAR_TYPE]);
	fn_set_ui_object_item_number[driver_highscores_button_values[BUTTON_TRACK]->type](driver_highscores_button_values[BUTTON_TRACK], 0);
	update_driver_highscores_value(driver_highscores_button_values[BUTTON_TRACK]);
	update_driver_highscores_table();
}

// FUNCTION: 0x4cf780
void update_driver_highscores_skills(void)
{
	int names[NUM_SKILLS] = {-1, 0x2fa, 0x2fb, 0x2f9};
	float values[NUM_SKILLS - 1];
	UI_OBJECT *titles;
	UI_OBJECT *obj;
	wchar_t text[128];
	int i;

	titles = get_ui_object(driver_highscores_screen, L"INFO_BAR_TYPE_1");
	obj = get_ui_object(titles, L"RECORD_NAME");
	fn_set_ui_object_text[obj->type](obj, get_text(0x1dd));
	obj = get_ui_object(titles, L"RECORD_VALUE");
	fn_set_ui_object_text[obj->type](obj, get_text(0x2a9));
	values[0] = get_driver_profile_best_air_distance();
	values[1] = get_driver_profile_best_drifting_distance();
	values[2] = get_driver_profile_best_wheel_spin_time();
	for (i = 1; i < NUM_SKILLS; i++)
	{
		obj = get_ui_object(driver_highscores_skill[i], L"RECORD_NAME");
		fn_set_ui_object_text[obj->type](obj, get_text(names[i]));
		obj = get_ui_object(driver_highscores_skill[i], L"RECORD_VALUE");
		if (i != SKILL_WHEEL_SPIN)
		{
			if (get_driver_profile_speed_units() == 1)
				safe_swprintf(text, 128, L"%0.0f %s", values[i - 1], get_text(0x307));
			else
				safe_swprintf(text, 128, L"%0.0f %s", values[i - 1] * FEET_PER_METRE, get_text(0x302));
		}
		else
			safe_swprintf(text, 128, L"%0.1f %s", values[i - 1], get_text(0x30f));
		fn_set_ui_object_text[obj->type](obj, text);
	}
}

// FUNCTION: 0x4cf900
void decrease_driver_highscores_value(UI_OBJECT *obj)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);
	int new_item = item;

	if (obj == driver_highscores_button_values[BUTTON_CAR_TYPE])
	{
		if (item > 1)
			new_item = item - 1;
		else
			new_item = NUM_CAR_GROUP_TYPES - 1;
	}
	else if (obj == driver_highscores_button_values[BUTTON_TRACK])
	{
		int number = get_number_of_items_in_track_database();

		if (item > 0)
			new_item = item - 1;
		else
			new_item = number - 1;
	}
	else
	{
#line 500 "\fr3\source\ui\ui_scrns\ui_dhsc.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_dhscore.c : Not a valid button value object");
	}
	fn_set_ui_object_item_number[obj->type](obj, new_item);
	update_driver_highscores_value(obj);
}

// FUNCTION: 0x4cf980
void increase_driver_highscores_value(UI_OBJECT *obj)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);
	int new_item = item;

	if (obj == driver_highscores_button_values[BUTTON_CAR_TYPE])
	{
		if (item < NUM_CAR_GROUP_TYPES - 1)
			new_item = item + 1;
		else
			new_item = 1;
	}
	else if (obj == driver_highscores_button_values[BUTTON_TRACK])
	{
		int number = get_number_of_items_in_track_database();

		if (item < number - 1)
			new_item = item + 1;
		else
			new_item = 0;
	}
	else
	{
#line 549 "\fr3\source\ui\ui_scrns\ui_dhsc.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_dhscore.c : Not a valid button value object");
	}
	fn_set_ui_object_item_number[obj->type](obj, new_item);
	update_driver_highscores_value(obj);
}

// FUNCTION: 0x4cfa00
void update_driver_highscores_value(UI_OBJECT *obj)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	if (obj == driver_highscores_button_values[BUTTON_CAR_TYPE])
		fn_set_ui_object_text_enum[driver_highscores_button_values[BUTTON_CAR_TYPE]->type](driver_highscores_button_values[BUTTON_CAR_TYPE], car_group_info[item].car_group_enum);
	else if (obj == driver_highscores_button_values[BUTTON_TRACK])
	{
		DATABASE_TRACK *track;

		get_number_of_items_in_track_database();
		track = (DATABASE_TRACK *)(func_4a4a60(get_track_database(), item) + 1);
		fn_set_ui_object_item_number2[obj->type](obj, (int)track);
		fn_set_ui_object_text_enum[obj->type](obj, track->text_enum);
		if (track->terrain_type == 1)
		{
			fn_set_ui_object_item_number[driver_highscores_button_values[BUTTON_CAR_TYPE]->type](driver_highscores_button_values[BUTTON_CAR_TYPE], 3);
			update_driver_highscores_value(driver_highscores_button_values[BUTTON_CAR_TYPE]);
			fn_set_ui_object_disabled[driver_highscores_button[BUTTON_CAR_TYPE]->type](driver_highscores_button[BUTTON_CAR_TYPE], 1);
		}
		else
			fn_set_ui_object_disabled[driver_highscores_button[BUTTON_CAR_TYPE]->type](driver_highscores_button[BUTTON_CAR_TYPE], 0);
		func_4a4be0(driver_highscores_button[BUTTON_CAR_TYPE]);
		func_4a2fd0(driver_highscores_button_values[BUTTON_CAR_TYPE], driver_highscores_button[BUTTON_CAR_TYPE]);
	}
	else
	{
#line 635 "\fr3\source\ui\ui_scrns\ui_dhsc.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_dhscore.c : Not a valid button value object");
	}
}

// FUNCTION: 0x4cfb00
void update_driver_highscores_table(void)
{
	TRACK_HIGHSCORES *table;
	HIGHSCORE_ITEM *item;
	int car_group;
	DATABASE_TRACK *track;
	int i;
	TRACK_HIGHSCORES *highscores;

	track = (DATABASE_TRACK *)fn_get_ui_object_item_number2[driver_highscores_button_values[BUTTON_TRACK]->type](driver_highscores_button_values[BUTTON_TRACK]);
	car_group = fn_get_ui_object_item_number[driver_highscores_button_values[BUTTON_CAR_TYPE]->type](driver_highscores_button_values[BUTTON_CAR_TYPE]);
	highscores = track->highscores;
	table = &highscores[car_group];
	for (i = 0; i < NUM_POSITIONS; i++)
		clear_driver_highscores_entry(i);
	item = table->items;
	for (i = 0; i < NUM_POSITIONS && item[i].valid; i++)
		set_driver_highscores_entry(i, &item[i]);
}

// FUNCTION: 0x4cfb70
void set_driver_highscores_entry(int i, HIGHSCORE_ITEM *item)
{
	UI_OBJECT *obj;
	wchar_t text[128];
	float time;

	obj = get_ui_object(driver_highscores_entries[i], L"NUMBER");
	safe_swprintf(text, 128, L"%d", i + 1);
	fn_set_ui_object_text[obj->type](obj, text);
	obj = get_ui_object(driver_highscores_entries[i], L"DRIVER_NAME");
	fn_set_ui_object_text[obj->type](obj, item->name);
	obj = get_ui_object(driver_highscores_entries[i], L"VEHICLE_NAME");
	fn_set_ui_object_text[obj->type](obj, get_text(item->car_name_enum));
	obj = get_ui_object(driver_highscores_entries[i], L"RECORD_VALUE");
	time = item->score * 0.001f;
	get_time_wstring(time, text);
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4cfc60
void clear_driver_highscores_entry(int i)
{
	UI_OBJECT *obj;

	obj = get_ui_object(driver_highscores_entries[i], L"NUMBER");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(driver_highscores_entries[i], L"DRIVER_NAME");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(driver_highscores_entries[i], L"VEHICLE_NAME");
	fn_set_ui_object_text[obj->type](obj, L"");
	obj = get_ui_object(driver_highscores_entries[i], L"RECORD_VALUE");
	fn_set_ui_object_text[obj->type](obj, L"");
}

// FUNCTION: 0x4cfcf0
void set_driver_highscores_titles_drawable(int drawable)
{
	UI_OBJECT *titles = get_ui_object(driver_highscores_screen, L"INFO_BAR_TYPE_2");
	UI_OBJECT *obj;

	obj = get_ui_object(titles, L"DRIVER_NAME");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(titles, L"VEHICLE_NAME");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(titles, L"RECORD_VALUE");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4cfd50
void set_driver_highscores_entry_drawable(int i, int drawable)
{
	UI_OBJECT *obj;

	obj = get_ui_object(driver_highscores_entries[i], L"NUMBER");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(driver_highscores_entries[i], L"DRIVER_NAME");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(driver_highscores_entries[i], L"VEHICLE_NAME");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(driver_highscores_entries[i], L"RECORD_VALUE");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4cfdd0
void driver_highscores_time_function(UI_OBJECT *obj, int arg)
{
	int i;

	set_ui_object_time_function(obj, 0);
	set_driver_highscores_titles_drawable(1);
	for (i = 0; i < NUM_POSITIONS; i++)
		set_driver_highscores_entry_drawable(i, 1);
}

// FUNCTION: 0x4cfe00
void hide_driver_highscores_table(void)
{
	int i;

	set_ui_object_time_function(get_ui_object(driver_highscores_screen, L"INFO_BAR_TYPE_2"), driver_highscores_time_function);
	set_driver_highscores_titles_drawable(0);
	for (i = 0; i < NUM_POSITIONS; i++)
		set_driver_highscores_entry_drawable(i, 0);
}

// FUNCTION: 0x4cfe40
void driver_highscores_draw_function(UI_OBJECT *obj, int arg)
{
	float thickness;
	float table_x2;
	float x_size;
	int i;
	UI_OBJECT *skill;
	float x_end;
	float x2;
	RGB_COLOUR colour;
	float table_x1;
	float x1;

	thickness = get_screen_height(main_screen) * LINE_THICKNESS;
	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 50;
	skill = driver_highscores_skill[1];
	x_size = fn_get_ui_object_x_size[skill->type](skill);
	x_end = fn_get_ui_object_virtual_x_end[skill->type](skill);
	x2 = get_screen_width(main_screen) * x_end + x_size;
	x1 = fn_get_ui_object_x[skill->type](skill);
	for (i = 0; i < 2; i++)
		func_419590(x1, driver_highscores_record_lines[i], x2, driver_highscores_record_lines[i], colour, thickness);
	skill = driver_highscores_entries[0];
	x_size = fn_get_ui_object_x_size[skill->type](skill);
	x_end = fn_get_ui_object_virtual_x_end[skill->type](skill);
	table_x2 = get_screen_width(main_screen) * x_end + x_size;
	table_x1 = fn_get_ui_object_x[skill->type](skill);
	for (i = 0; i < 4; i++)
		func_419590(table_x1, driver_highscores_entry_lines[i], table_x2, driver_highscores_entry_lines[i], colour, thickness);
}
