/* \fr3\source\ui\ui_scrns\ui_high.c: the high score tables (UI\HIGH.UI): the best lap times of a track for a group of cars,
   both chosen with left and right. After a race it shows the table of that race. The screen, group, track and file names are
   FR2's; FR3 rewrote the rest. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <colour.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <entity.h>
#include <ent_data.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>
#include "../../database/db_car.h"

#define TABLE_TEXT_LENGTH 64

typedef enum
{
	HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_INVALID,
	HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP,
	HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_TRACK,
	NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES
} HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES;

typedef enum
{
	HIGH_SCORE_TABLE_COLUMN_TYPE_INVALID,
	HIGH_SCORE_TABLE_COLUMN_TYPE_CAR,
	HIGH_SCORE_TABLE_COLUMN_TYPE_DRIVER_INITIALS,
	HIGH_SCORE_TABLE_COLUMN_TYPE_LAP_TIME,
	HIGH_SCORE_TABLE_COLUMN_TYPE_POSITION,
	NUM_HIGH_SCORE_TABLE_COLUMN_TYPES
} HIGH_SCORE_TABLE_COLUMN_TYPES;

/* What the table shows: a button with an arrow on each side. */
typedef struct
{
	UI_OBJECT *button;
	UI_OBJECT *left_arrow;
	UI_OBJECT *right_arrow;
} FACTOR_BUTTON;

extern char *func_49c580(void);									/* the race's track name */
extern ENTITY *get_session_entity(void);
extern LINKED_LIST *get_track_database(void);
extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern wchar_t *get_time_wstring(float source_time, wchar_t *buffer);
extern void func_419590(float x1, float y1, float x2, float y2, RGB_COLOUR colour, float thickness);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a2a30(UI_OBJECT *obj, int a, int b);
extern void func_4a2fd0(UI_OBJECT *obj, UI_OBJECT *parent);
extern void func_4a3190(UI_OBJECT *value, UI_OBJECT *left, UI_OBJECT *right);
extern void func_4a38a0(UI_OBJECT *obj, int a);

void setup_high_score_list_boxes(void);
void setup_high_score_buttons(void);
void empty_high_score_list_boxes(void);
void high_score_screen_notify_function(UI_OBJECT *obj, int arg);
void high_score_table_time_function(UI_OBJECT *obj, int arg);
void high_score_button_highlighted_function(UI_OBJECT *obj, int arg);
void change_high_score_car_group(int direction);
void change_high_score_track(int direction);
void high_score_select_function(UI_OBJECT *obj, int arg);
void update_high_score_screen(void);
void update_high_score_table(void);
void fill_high_score_table(void);
void add_high_score_lap_time(int score, RGB_COLOUR *colour);
void update_high_score_titles(void);
void update_high_score_buttons(void);
void high_score_draw_function(UI_OBJECT *obj, int arg);
int get_high_score_button_index(UI_OBJECT *obj);
void set_high_score_titles_drawable(int drawable);
void set_high_score_table_drawable(int drawable);
void set_high_score_buttons_drawable(int drawable);
int get_high_score_car_group(void);
DATABASE_TRACK *get_high_score_track(void);
void set_high_score_backgrounds_drawable(int drawable);
void high_score_background_time_function(UI_OBJECT *obj, int arg);
void high_score_back_function(void);

wchar_t *high_score_table_display_factor_type_names[NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES] =
{
	L"HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_INVALID",
	L"HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP",
	L"HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_TRACK"
};

wchar_t *high_score_table_column_type_names[NUM_HIGH_SCORE_TABLE_COLUMN_TYPES] =
{
	L"HIGH_SCORE_SCREEN_TABLE_COLUMN_TYPE_INVALID",
	L"HIGH_SCORE_TABLE_COLUMN_TYPE_CAR",
	L"HIGH_SCORE_TABLE_COLUMN_TYPE_DRIVER_INITIALS",
	L"HIGH_SCORE_TABLE_COLUMN_TYPE_LAP_TIME",
	L"HIGH_SCORE_TABLE_COLUMN_TYPE_POSITION"
};

static UI_OBJECT *ui_high_score_screen;
static UI_OBJECT *screen_background;
static UI_OBJECT *ui_table_background;
static UI_OBJECT *table_list_boxes[NUM_HIGH_SCORE_TABLE_COLUMN_TYPES];
static FACTOR_BUTTON factor_buttons[NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES];
static int current_button;
static int car_group_type;
static LINKED_LIST_ELEMENT *track_list_element;
static RGB_COLOUR table_text_colour;
static RGB_COLOUR new_score_colour;

// FUNCTION: 0x4b5100
void initialise_ui_high_score_screens(void)
{
	ui_high_score_screen = get_screen_ui_object(L"UI\\HIGH.UI");
	screen_background = get_ui_object(ui_high_score_screen, L"SCREEN_BG_PANEL");
	ui_table_background = get_ui_object(ui_high_score_screen, L"TABLE_BACKGROUND");
	track_list_element = get_track_database()->first_element;
	current_button = HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP;
	car_group_type = 1;
	fn_set_ui_object_draw_function[ui_high_score_screen->type](ui_high_score_screen, high_score_draw_function);
	fn_set_ui_object_function[ui_high_score_screen->type](ui_high_score_screen, high_score_screen_notify_function);
	fn_set_ui_object_notify_on[ui_high_score_screen->type](ui_high_score_screen, 3);
	setup_high_score_list_boxes();
	setup_high_score_buttons();
	table_text_colour.r = 200;
	table_text_colour.g = 200;
	table_text_colour.b = 200;
	table_text_colour.a = 255;
	new_score_colour.r = 255;
	new_score_colour.g = 255;
	new_score_colour.b = 153;
	new_score_colour.a = 255;
}

// FUNCTION: 0x4b51d0
void setup_high_score_list_boxes(void)
{
	int i;
	wchar_t id[64];

	set_high_score_table_drawable(0);
	set_high_score_titles_drawable(0);
	for (i = 1; i < NUM_HIGH_SCORE_TABLE_COLUMN_TYPES; i++)
	{
		safe_swprintf(id, 64, L"%s_LIST_BOX", high_score_table_column_type_names[i]);
		table_list_boxes[i] = get_ui_object(ui_high_score_screen, id);
		fn_set_ui_object_list_box_y_space[table_list_boxes[i]->type](table_list_boxes[i], 4.3f);
	}
}

// FUNCTION: 0x4b5240
void setup_high_score_buttons(void)
{
	int i;
	wchar_t id[64];

	for (i = 1; i < NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES; i++)
	{
		safe_swprintf(id, 64, L"%s_BUTTON", high_score_table_display_factor_type_names[i]);
		factor_buttons[i].button = get_ui_object(ui_high_score_screen, id);
		safe_swprintf(id, 64, L"%s_LEFT_ARROW", high_score_table_display_factor_type_names[i]);
		factor_buttons[i].left_arrow = get_ui_object(ui_high_score_screen, id);
		safe_swprintf(id, 64, L"%s_RIGHT_ARROW", high_score_table_display_factor_type_names[i]);
		factor_buttons[i].right_arrow = get_ui_object(ui_high_score_screen, id);
		fn_set_ui_object_item_number[factor_buttons[i].button->type](factor_buttons[i].button, i);
		fn_set_ui_object_function[factor_buttons[i].button->type](factor_buttons[i].button, high_score_select_function);
		fn_set_ui_object_highlighted_function[factor_buttons[i].button->type](factor_buttons[i].button,
			high_score_button_highlighted_function);
	}
}

// FUNCTION: 0x4b5350
void empty_high_score_list_boxes(void)
{
	int i;

	for (i = 1; i < NUM_HIGH_SCORE_TABLE_COLUMN_TYPES; i++)
		ui_object_destroy_list_items(table_list_boxes[i]);
}

// FUNCTION: 0x4b5370
void high_score_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj) == 1)
	{
		int show_buttons;

		set_ui_selected_object(factor_buttons[current_button].button);
		if (get_gameflow_current_ui_module_type() == UI_MODULE_HIGH_SCORE_TABLE)
		{
			func_4a2a30(obj, 0, 1);
			show_buttons = 0;
			current_button = HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP;
			fn_set_ui_object_clear[ui_high_score_screen->type](ui_high_score_screen, 1);
			set_ui_object_time_function(ui_table_background, high_score_table_time_function);
			set_high_score_backgrounds_drawable(0);
			set_ui_object_time_function(screen_background, high_score_background_time_function);
		}
		else
		{
			func_4a2980(obj, 0x1a3, 0, 1);
			show_buttons = 1;
			fn_set_ui_object_clear[ui_high_score_screen->type](ui_high_score_screen, 0);
		}
		set_high_score_titles_drawable(0);
		set_high_score_table_drawable(0);
		set_high_score_buttons_drawable(show_buttons);
		update_high_score_screen();
		set_back_event_function_ptr(high_score_back_function);
	}
	else
	{
		set_ui_object_time_function(screen_background, 0);
		set_ui_object_time_function(ui_table_background, 0);
		empty_high_score_list_boxes();
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4b5480
void high_score_table_time_function(UI_OBJECT *obj, int arg)
{
	set_high_score_titles_drawable(1);
	set_high_score_table_drawable(1);
	set_ui_object_time_function(obj, 0);
}

// FUNCTION: 0x4b54b0
void high_score_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id;

	if (get_gameflow_current_ui_module_type() == UI_MODULE_HIGH_SCORE_TABLE)
		return;
	button_id = fn_get_ui_object_item_number[obj->type](obj);
	current_button = get_high_score_button_index(obj);
	if (arg)
	{
		int *direction = (int *)arg;

		if (*direction == 3 || *direction == 2)
		{
			switch (button_id)
			{
				default:
#line 463 "\fr3\source\ui\ui_scrns\ui_high.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Invalid Button ID %d", button_id);
					break;
				case HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_TRACK:
					change_high_score_track(*direction);
					break;
				case HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP:
					change_high_score_car_group(*direction);
					break;
			}
		}
	}
	update_high_score_screen();
}

// FUNCTION: 0x4b5550
void change_high_score_car_group(int direction)
{
	if (direction == 3)
		car_group_type++;
	else if (direction == 2)
		car_group_type--;
	if (car_group_type >= NUM_CAR_GROUP_TYPES)
		car_group_type = 1;
	else if (car_group_type <= 0)
		car_group_type = NUM_CAR_GROUP_TYPES - 1;
}

// FUNCTION: 0x4b5590
void change_high_score_track(int direction)
{
	LINKED_LIST *track_list = get_track_database();

	if (direction == 3)
	{
		track_list_element = track_list_element->next;
		if (!track_list_element)
			track_list_element = track_list->first_element;
	}
	else if (direction == 2)
	{
		track_list_element = track_list_element->prev;
		if (!track_list_element)
			track_list_element = get_linked_list_last_element(track_list);
	}
}

// FUNCTION: 0x4b55e0
void high_score_select_function(UI_OBJECT *obj, int arg)
{
	set_high_score_titles_drawable(0);
	set_high_score_table_drawable(0);
	set_high_score_backgrounds_drawable(0);
	func_4a38a0(ui_high_score_screen, 1);
}

// FUNCTION: 0x4b5610
void update_high_score_screen(void)
{
	update_high_score_buttons();
	update_high_score_table();
}

// FUNCTION: 0x4b5620
void update_high_score_table(void)
{
	empty_high_score_list_boxes();
	fill_high_score_table();
}

// FUNCTION: 0x4b5630
void fill_high_score_table(void)
{
	int i;
	DATABASE_TRACK *track_data;
	int car_group;

	update_high_score_titles();
	track_data = get_high_score_track();
	car_group = get_high_score_car_group();
	for (i = 0; i < NUMBER_OF_HIGHSCORES; i++)
	{
		RGB_COLOUR colour;
		HIGHSCORE_ITEM score;
		wchar_t text[TABLE_TEXT_LENGTH];

		score = track_data->highscores[car_group].items[i];
		if (score.data_2 == 1)
			colour = new_score_colour;
		else
			colour = table_text_colour;
		safe_swprintf(text, TABLE_TEXT_LENGTH, L"%d", i + 1);
		add_to_pop_up_list(text, table_list_boxes[HIGH_SCORE_TABLE_COLUMN_TYPE_POSITION], 0, 0, 2, colour);
		if (score.valid == 1)
		{
			safe_swprintf(text, TABLE_TEXT_LENGTH, L"%s", score.name);
			add_to_pop_up_list(text, table_list_boxes[HIGH_SCORE_TABLE_COLUMN_TYPE_DRIVER_INITIALS], 0, 0, 2, colour);
			safe_swprintf(text, TABLE_TEXT_LENGTH, L"%s", get_text(score.car_name_enum));
			add_to_pop_up_list(text, table_list_boxes[HIGH_SCORE_TABLE_COLUMN_TYPE_CAR], 0, 0, 2, colour);
			add_high_score_lap_time(score.score, &colour);
		}
	}
}

// FUNCTION: 0x4b5780
void add_high_score_lap_time(int score, RGB_COLOUR *colour)
{
	float time;
	wchar_t text[TABLE_TEXT_LENGTH];

	time = score * 0.001f;
	get_time_wstring(time, text);
	add_to_pop_up_list(text, table_list_boxes[HIGH_SCORE_TABLE_COLUMN_TYPE_LAP_TIME], 0, 0, 2, *colour);
}

// FUNCTION: 0x4b57d0
void update_high_score_titles(void)
{
	DATABASE_TRACK *track_data;
	UI_OBJECT *track_name;
	UI_OBJECT *vehicle_name;
	wchar_t track_text[128];
	wchar_t vehicle_text[128];

	track_data = get_high_score_track();
	track_name = get_ui_object(ui_high_score_screen, L"TRACK_NAME_TEXT");
	safe_swprintf(track_text, 128, L"%s : %s", get_text(0x1d5), get_text(track_data->text_enum));
	fn_set_ui_object_text[track_name->type](track_name, track_text);
	vehicle_name = get_ui_object(ui_high_score_screen, L"VEHICLE_NAME_TEXT");
	car_group_type = get_high_score_car_group();
	safe_swprintf(vehicle_text, 128, L"%s : %s", get_text(0x381), get_text(car_group_info[car_group_type].car_group_enum));
	fn_set_ui_object_text[vehicle_name->type](vehicle_name, vehicle_text);
}

// FUNCTION: 0x4b58a0
void update_high_score_buttons(void)
{
	DATABASE_TRACK *track_data = get_high_score_track();
	int i;

	fn_set_ui_object_text_enum[factor_buttons[HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP].button->type](factor_buttons[HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_CAR_GROUP].button, car_group_info[car_group_type].car_group_enum);
	fn_set_ui_object_text_enum[factor_buttons[HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_TRACK].button->type](factor_buttons[HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPE_TRACK].button, track_data->text_enum);
	for (i = 1; i < NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES; i++)
	{
		fn_get_ui_object_text_enum[factor_buttons[i].button->type](factor_buttons[i].button);
		func_4a2fd0(factor_buttons[i].left_arrow, factor_buttons[i].button);
		func_4a2fd0(factor_buttons[i].right_arrow, factor_buttons[i].button);
		func_4a3190(factor_buttons[i].button, factor_buttons[i].left_arrow, factor_buttons[i].right_arrow);
	}
}

/* The lines between the rows; they are never drawn, their second y is compared with itself. */

// FUNCTION: 0x4b5940
void high_score_draw_function(UI_OBJECT *obj, int arg)
{
	float x_size;
	UI_OBJECT *background = get_ui_object(ui_high_score_screen, L"TABLE_RECORDS_BACKGROUND");
	float y_size;
	int i;
	float x1;
	float y;
	float x2;
	float time_length;
	RGB_COLOUR colour = sys_col_black;
	float start_time = fn_get_ui_object_colour_start_time[background->type](background);

	time_length = fn_get_ui_object_colour_time_length[background->type](background);
	if (time_length > 0.0f)
		colour.a = (int)((time_length < start_time ? time_length : start_time) / time_length * 255.0f);
	x1 = fn_get_ui_object_x[background->type](background);
	y = fn_get_ui_object_y[background->type](background);
	x_size = fn_get_ui_object_x_size[background->type](background);
	y_size = fn_get_ui_object_y_size[background->type](background) * 0.2f;
	x2 = x1 + x_size;
	for (i = 0; i < 4; i++)
	{
		float y1 = y + (i + 1) * y_size;

		if (x1 != x2 && y1 != y1)
			func_419590(x1, y1, x2, y1, colour, 0.5f);
	}
}

// FUNCTION: 0x4b5a60
UI_OBJECT *get_ui_high_score_screen(void)
{
	return ui_high_score_screen;
}

// FUNCTION: 0x4b5a70
int get_high_score_button_index(UI_OBJECT *obj)
{
	int index = -1;
	int i;

	for (i = 0; i < NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES; i++)
	{
		if (obj == factor_buttons[i].button)
		{
			index = i;
			break;
		}
	}
	return index;
}

// FUNCTION: 0x4b5ab0
void set_high_score_titles_drawable(int drawable)
{
	UI_OBJECT *obj = get_ui_object(ui_high_score_screen, L"TRACK_NAME_TEXT");

	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(ui_high_score_screen, L"VEHICLE_NAME_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4b5af0
void set_high_score_table_drawable(int drawable)
{
	UI_OBJECT *obj;
	int i;
	wchar_t id[64];

	obj = get_ui_object(ui_high_score_screen, L"TABLE_HEADER_DRIVER_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(ui_high_score_screen, L"TABLE_HEADER_CAR_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(ui_high_score_screen, L"TABLE_HEADER_LAP_TIME_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	for (i = 1; i < NUM_HIGH_SCORE_TABLE_COLUMN_TYPES; i++)
	{
		safe_swprintf(id, 64, L"%s_LIST_BOX", high_score_table_column_type_names[i]);
		table_list_boxes[i] = get_ui_object(ui_high_score_screen, id);
		fn_set_ui_object_drawable[table_list_boxes[i]->type](table_list_boxes[i], drawable);
	}
}

// FUNCTION: 0x4b5bb0
void set_high_score_buttons_drawable(int drawable)
{
	int i;

	for (i = 1; i < NUM_HIGH_SCORE_TABLE_DISPLAY_FACTOR_TYPES; i++)
	{
		fn_set_ui_object_drawable[factor_buttons[i].button->type](factor_buttons[i].button, drawable);
		fn_set_ui_object_drawable[factor_buttons[i].left_arrow->type](factor_buttons[i].left_arrow, drawable);
		fn_set_ui_object_drawable[factor_buttons[i].right_arrow->type](factor_buttons[i].right_arrow, drawable);
	}
}

// FUNCTION: 0x4b5c00
int get_high_score_car_group(void)
{
	if (get_gameflow_current_ui_module_type() == UI_MODULE_HIGH_SCORE_TABLE)
	{
		SESSION_ENTITY *session = get_session_entity()->data;
		CAR_ENTITY *car = session->player_cars[0]->data;

		return ((DATABASE_CAR *)car->data_208)->car_group_type;
	}
	return car_group_type;
}

// FUNCTION: 0x4b5c30
DATABASE_TRACK *get_high_score_track(void)
{
	if (get_gameflow_current_ui_module_type() == UI_MODULE_HIGH_SCORE_TABLE)
		return get_database_track_data(func_49c580());
	return (DATABASE_TRACK *)(track_list_element + 1);
}

// FUNCTION: 0x4b5c50
void set_high_score_backgrounds_drawable(int drawable)
{
	UI_OBJECT *obj = get_ui_object(ui_high_score_screen, L"TRACK_RECORDS_TITLE_BACKGROUND");

	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(ui_high_score_screen, L"TRACK_RECORDS_BACKGROUND");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(ui_high_score_screen, L"TABLE_BACKGROUND");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4b5cb0
void high_score_background_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	set_high_score_backgrounds_drawable(1);
}

// FUNCTION: 0x4b5cc0
void high_score_back_function(void)
{
}
