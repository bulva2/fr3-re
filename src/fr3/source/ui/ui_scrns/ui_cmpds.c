/* \fr3\source\ui\ui_scrns\ui_cmpds.c: the details of a competition (UI\CMPDS.UI): a table with its rounds or its standings, the
   class of cars and what can be won. File name from its error messages; names are ours, the column and detail types the
   original's. Original range 0x4adf20-0x4aefd3. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <linklist.h>
#include <gametype.h>
#include <db_comp.h>
#include <db_game.h>
#include <db_track.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include "../../database/db_car.h"
#include <ui_funcs.h>

#define GOAL_TYPE_COMPETITION_POSITION 4
#define REWARD_TYPE_CAR 1
#define REWARD_TYPE_CHALLENGE 2
#define REWARD_TYPE_COMPETITION 3
#define REWARD_TYPE_CUP 4
#define REWARD_TYPE_GAME_MODE 5
#define REWARD_TYPE_LIVERY 6
#define REWARD_TYPE_MOVIE 7
#define REWARD_TYPE_PICTURE_PACK 8
#define REWARD_TYPE_SHIELD 9
#define REWARD_TYPE_TOKEN 10
#define REWARD_TYPE_TRACK 11
#define REWARD_TYPE_TROPHY 12

#define TABLE_ROUNDS 1
#define TABLE_LEADER_BOARD 2

enum
{
	COMPETITION_TABLE_COLUMN_TYPE_INVALID,
	COMPETITION_TABLE_COLUMN_TYPE_PLACE,
	COMPETITION_TABLE_COLUMN_TYPE_POINTS,
	COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME,
	COMPETITION_TABLE_COLUMN_TYPE_ROUND_NUMBER,
	NUM_COMPETITION_TABLE_COLUMN_TYPES
};

enum
{
	COMPETITION_DETAIL_TYPE_INVALID,
	COMPETITION_DETAIL_TYPE_AVAILABLE_TO_WIN,
	COMPETITION_DETAIL_TYPE_VEHICLE,
	NUM_COMPETITION_DETAIL_TYPES
};

typedef struct
{
	int type;
	int value;
} REWARD;

extern void *get_key_c_graphic(void);
extern LINKED_LIST *get_car_database(void);
extern LINKED_LIST *get_gameplay_database(void);
extern int get_reward_unlocked(int type, int index);
extern void *find_next_goal(LINKED_LIST_ELEMENT **objective_out, void *after, int type, int a, int b, int c);
extern REWARD *get_next_goal_reward(LINKED_LIST_ELEMENT *objective_element, REWARD *after, void *goal, int level);
extern int get_gameflow_current_competition_id(void);
extern DATABASE_CAR *get_competition_player_car(void);
extern int get_competition_current_stage(void);
extern int get_competition_stage_position(int index, int stage);
extern int get_competition_points_for_position(int position);
extern int get_competition_table_position(int car);
extern void update_competition_table(void);
extern void get_competition_table_entry(int *car, int *points, int position);
extern int get_competition_driver_car_text_enum(int car);

void initialise_competition_details_accept(void);
void hide_competition_details_table(void);
void set_competition_details_columns(void);
void set_competition_details_objects(void);
void set_competition_details_menu_bar(UI_OBJECT *obj);
void clear_competition_details_table(void);
void competition_details_notify_function(UI_OBJECT *obj, int arg);
void competition_details_highlighted_function(UI_OBJECT *obj, int arg);
void competition_details_select_function(UI_OBJECT *obj, int arg);
void update_competition_details(void);
void set_competition_details_name(int text);
void set_competition_details_icon(char *filename, char *gameplay_filename);
void fill_competition_details_rounds(DATABASE_COMPETITION *competition);
void fill_competition_details_leader_board(DATABASE_CAR *player_car, DATABASE_COMPETITION *competition);
void set_competition_details_round_titles(void);
void set_competition_details_total(DATABASE_COMPETITION *competition);
void set_competition_details_leader_board_titles(void);
void update_competition_details_texts(DATABASE_COMPETITION *competition);
void set_competition_details_vehicle(int type, DATABASE_COMPETITION *competition);
void set_competition_details_rewards(int type, DATABASE_COMPETITION *competition);
void competition_details_time_function(UI_OBJECT *obj, int arg);
void get_competition_place_text(int place, wchar_t *text, int size);
void initialise_competition_details_events(void);
void competition_details_table_pressed(EVENT *event);
void start_competition_details_animation(int forward);
void competition_details_animation_time_function(UI_OBJECT *obj, int arg);

wchar_t *competition_table_column_type_names[NUM_COMPETITION_TABLE_COLUMN_TYPES] =
{
	L"COMPETITION_TABLE_COLUMN_TYPE_INVALID",
	L"COMPETITION_TABLE_COLUMN_TYPE_PLACE",
	L"COMPETITION_TABLE_COLUMN_TYPE_POINTS",
	L"COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME",
	L"COMPETITION_TABLE_COLUMN_TYPE_ROUND_NUMBER"
};
wchar_t *competition_detail_type_names[NUM_COMPETITION_DETAIL_TYPES] =
{
	L"COMPETITION_DETAIL_TYPE_INVALID",
	L"COMPETITION_DETAIL_TYPE_AVAILABLE_TO_WIN",
	L"COMPETITION_DETAIL_TYPE_VEHICLE"
};
int competition_details_table_type = 0;
RGB_COLOUR comp_details_text_colour;
UI_OBJECT *comp_details_screen_ptr;
UI_OBJECT *comp_details_background;						/* never used */
UI_OBJECT *comp_details_menu_bar;
UI_OBJECT *competition_table_column[NUM_COMPETITION_TABLE_COLUMN_TYPES];
UI_OBJECT *competition_detail[NUM_COMPETITION_DETAIL_TYPES];

// FUNCTION: 0x4adf20
void initialise_ui_competition_details_screens(void)
{
	UI_OBJECT *icon;

	comp_details_screen_ptr = get_screen_ui_object(L"UI\\CMPDS.UI");
	comp_details_menu_bar = get_ui_object(comp_details_screen_ptr, L"MENUBAR");
	fn_set_ui_object_notify_on[comp_details_screen_ptr->type](comp_details_screen_ptr, 3);
	fn_set_ui_object_function[comp_details_screen_ptr->type](comp_details_screen_ptr, competition_details_notify_function);
	set_competition_details_columns();
	set_competition_details_objects();
	icon = get_ui_object(comp_details_screen_ptr, L"VIEW_LEADER_BOARD_ICON");
	fn_set_ui_object_texture_graphic[icon->type](icon, get_key_c_graphic());
}

// FUNCTION: 0x4adfa0
void initialise_competition_details_accept(void)
{
	UI_OBJECT *accept = get_ui_object(comp_details_screen_ptr, L"ACCEPT");

	fn_set_ui_object_function[accept->type](accept, competition_details_select_function);
	fn_set_ui_object_highlighted_function[accept->type](accept, competition_details_highlighted_function);
	set_ui_selected_object(accept);
}

// FUNCTION: 0x4adfe0
void hide_competition_details_table(void)
{
	UI_OBJECT *obj;

	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_HEADER_TEXT_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_LIST_BOX_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_FOOTER_TEXT_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_BODY_GRAPHIC");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_BODY_GRAPHIC_CENTRE");
	fn_set_ui_object_drawable[obj->type](obj, 0);
}

// FUNCTION: 0x4ae070
void set_competition_details_columns(void)
{
	wchar_t id[64];
	int i;

	for (i = 1; i < NUM_COMPETITION_TABLE_COLUMN_TYPES; i++)
	{
		safe_swprintf(id, 64, L"%s_LIST_BOX", competition_table_column_type_names[i]);
		competition_table_column[i] = get_ui_object(comp_details_screen_ptr, id);
		fn_set_ui_object_list_box_y_space[competition_table_column[i]->type](competition_table_column[i], 1.7f);
		comp_details_text_colour.r = 0xc8;
		comp_details_text_colour.g = 0xc8;
		comp_details_text_colour.b = 0xc8;
		comp_details_text_colour.a = 0xff;
	}
}

// FUNCTION: 0x4ae0f0
void set_competition_details_objects(void)
{
	wchar_t id[64];
	int i;

	for (i = 1; i < NUM_COMPETITION_DETAIL_TYPES; i++)
	{
		safe_swprintf(id, 64, L"%s_TEXT", competition_detail_type_names[i]);
		competition_detail[i] = get_ui_object(comp_details_screen_ptr, id);
	}
}

// FUNCTION: 0x4ae150
void set_competition_details_menu_bar(UI_OBJECT *obj)
{
	float x = fn_get_ui_object_x_end[obj->type](obj);
	float y = fn_get_ui_object_y_end[obj->type](obj);

	fn_set_ui_object_x_end[comp_details_menu_bar->type](comp_details_menu_bar, x);
	fn_set_ui_object_y_end[comp_details_menu_bar->type](comp_details_menu_bar, y);
}

// FUNCTION: 0x4ae1a0
void clear_competition_details_table(void)
{
	int i;

	for (i = 1; i < NUM_COMPETITION_TABLE_COLUMN_TYPES; i++)
		ui_object_destroy_list_items(competition_table_column[i]);
}

// FUNCTION: 0x4ae1c0
void competition_details_notify_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *title;
	UI_OBJECT *view;
	UI_OBJECT *icon;
	wchar_t text[128];

	if (fn_get_ui_object_drawable[obj->type](obj) == 1)
	{
		title = get_ui_object(comp_details_screen_ptr, L"VEHICLE_CLASS_TXT");
		safe_swprintf(text, 128, L"%s:", get_text(0x381));
		fn_set_ui_object_text[title->type](title, text);
		title = get_ui_object(comp_details_screen_ptr, L"REWARDS_TITLE_TXT");
		safe_swprintf(text, 64, L"%s:", get_text(0x2e4));
		fn_set_ui_object_text[title->type](title, text);
		view = get_ui_object(comp_details_screen_ptr, L"VIEW_LEADER_BOARD_TEXT");
		icon = get_ui_object(comp_details_screen_ptr, L"VIEW_LEADER_BOARD_ICON");
		if (get_competition_current_stage())
		{
			initialise_competition_details_events();
			fn_set_ui_object_drawable[view->type](view, 1);
			fn_set_ui_object_drawable[icon->type](icon, 1);
		}
		else
		{
			fn_set_ui_object_drawable[view->type](view, 0);
			fn_set_ui_object_drawable[icon->type](icon, 0);
		}
		competition_details_table_type = TABLE_ROUNDS;
		fn_set_ui_object_text_enum[view->type](view, 0x2e0);
		initialise_screen(obj, 0x2dc, 1, 1);
		initialise_competition_details_accept();
		hide_competition_details_table();
		set_ui_object_time_function(get_ui_object(comp_details_screen_ptr, L"TABLE_BACKGROUND"), competition_details_time_function);
		update_competition_details();
	}
	else
	{
		get_ui_object(comp_details_screen_ptr, L"TABLE_BACKGROUND");
		clear_competition_details_table();
	}
}

// FUNCTION: 0x4ae370
void competition_details_highlighted_function(UI_OBJECT *obj, int arg)
{
	set_competition_details_menu_bar(obj);
	update_competition_details();
}

// FUNCTION: 0x4ae380
void competition_details_select_function(UI_OBJECT *obj, int arg)
{
	hide_competition_details_table();
	start_screen_select_animation(comp_details_screen_ptr);
}

// FUNCTION: 0x4ae390
void update_competition_details(void)
{
	UI_OBJECT *difficulty;
	LINKED_LIST_ELEMENT *element;
	DATABASE_COMPETITION *competition;
	DATABASE_CAR *car;
	LINKED_LIST *gameplay_database;
	int stage;
	wchar_t *text;

	difficulty = get_ui_object(comp_details_screen_ptr, L"TABLE_DIFFICULTY");
	clear_competition_details_table();
	element = get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id());
	car = get_competition_player_car();
	set_competition_details_name(((DATABASE_COMPETITION *)(element + 1))->text);
	gameplay_database = get_gameplay_database();
	stage = get_competition_current_stage();
	competition = (DATABASE_COMPETITION *)(element + 1);
	element = get_linked_list_element_from_id(gameplay_database, competition->track_game_types[stage]);
	set_competition_details_icon(competition->icon_filename, ((DATABASE_GAMEPLAY *)(element + 1))->icon_filename);
	update_competition_details_texts(competition);
	if (competition_details_table_type == TABLE_ROUNDS)
		fill_competition_details_rounds(competition);
	else
		fill_competition_details_leader_board(car, competition);
	set_competition_details_total(competition);
	text = 0;
	switch (competition->difficulty_level)
	{
		case 1:
			text = get_text(0x10d);
			break;
		case 3:
			text = get_text(0x10e);
			break;
		case 2:
			text = get_text(0x10f);
			break;
		default:
#line 684 "\fr3\source\ui\ui_scrns\ui_cmpds.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_cmpds.c : Not a valid difficulty level");
	}
	fn_set_ui_object_text[difficulty->type](difficulty, text);
}

// FUNCTION: 0x4ae4a0
void set_competition_details_name(int text)
{
	UI_OBJECT *obj = get_ui_object(comp_details_screen_ptr, L"ACCEPT");

	fn_set_ui_object_text[obj->type](obj, get_text(text));
}

// FUNCTION: 0x4ae4d0
void set_competition_details_icon(char *filename, char *gameplay_filename)
{
	UI_OBJECT *graphic;
	char path[64];

	graphic = get_ui_object(comp_details_screen_ptr, L"TABLE_BODY_GRAPHIC_CENTRE");
	safe_sprintf(path, 64, "GRAPHICS\\GAME\\CMPICON\\%s.PSD", filename);
	fn_set_ui_object_texture_graphic[graphic->type](graphic, get_texture_graphic_from_filename(path));
}

// FUNCTION: 0x4ae520
void fill_competition_details_rounds(DATABASE_COMPETITION *competition)
{
	wchar_t text[64];
	int stage;
	int i;
	int position;
	int points;

	stage = get_competition_current_stage();
	for (i = 0; i < competition->number_of_tracks; i++)
	{
		safe_swprintf(text, 64, L"%d:", i + 1);
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_ROUND_NUMBER], 0, 0, 2, comp_details_text_colour);
		safe_swprintf(text, 64, L"%s", get_text(((DATABASE_TRACK *)competition->tracks[i])->text_enum));
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME], 0, 0, 2, comp_details_text_colour);
		position = 0;
		if (i < stage)
			position = get_competition_stage_position(0, i + 1);
		get_competition_place_text(position, text, 64);
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_PLACE], 0, 0, 2, comp_details_text_colour);
		points = 0;
		if (position > 0)
			points = get_competition_points_for_position(position);
		safe_swprintf(text, 64, L"%d", points);
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_POINTS], 0, 0, 2, comp_details_text_colour);
	}
	set_competition_details_round_titles();
}

// FUNCTION: 0x4ae680
void fill_competition_details_leader_board(DATABASE_CAR *player_car, DATABASE_COMPETITION *competition)
{
	wchar_t text[64];
	int i;
	int car;
	int points;
	RGB_COLOUR colour;
	RGB_COLOUR player_colour;
	wchar_t *name;

	get_competition_current_stage();
	for (i = 1; i <= competition->number_of_cars + 1; i++)
	{
		points = 0;
		car = 0;
		get_competition_table_entry(&car, &points, i);
		if (car == 0)
		{
			player_colour.r = 0xff;
			player_colour.g = 0xff;
			player_colour.b = 0x99;
			player_colour.a = 0xff;
			colour = player_colour;
		}
		else
			colour = comp_details_text_colour;
		safe_swprintf(text, 64, L"%d:", i);
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_ROUND_NUMBER], 0, 0, 2, colour);
		name = get_text(get_competition_driver_car_text_enum(car));
		add_to_pop_up_list(name, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME], 0, 0, 2, colour);
		safe_swprintf(text, 64, L"%d", points);
		add_to_pop_up_list(text, competition_table_column[COMPETITION_TABLE_COLUMN_TYPE_POINTS], 0, 0, 2, colour);
	}
	set_competition_details_leader_board_titles();
}

// FUNCTION: 0x4ae780
void set_competition_details_round_titles(void)
{
	UI_OBJECT *obj;

	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME_HEADER_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, 0x2dd);
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_PLACE_HEADER_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, 0x30a);
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_POINTS_HEADER_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, 0x2df);
	fn_set_ui_object_drawable[obj->type](obj, 1);
}

// FUNCTION: 0x4ae820
void set_competition_details_total(DATABASE_COMPETITION *competition)
{
	UI_OBJECT *total;
	int car;
	int points;
	int stage;
	int position;
	wchar_t place[32];
	wchar_t text[64];

	update_competition_table();
	stage = get_competition_current_stage();
	position = 0;
	if (stage > 0)
		position = get_competition_table_position(0);
	get_competition_place_text(position, place, 32);
	safe_swprintf(text, 64, L"%s %d %s: %s", get_text(0x2e1), stage, get_text(0x2e2), place);
	points = 0;
	if (stage > 0)
		get_competition_table_entry(&car, &points, position);
	total = get_ui_object(comp_details_screen_ptr, L"TABLE_FOOTER_TOTAL_POINTS_TEXT");
	fn_set_ui_object_drawable[total->type](total, 1);
	safe_swprintf(text, 64, L"%s: %d", get_text(0x2e3), points);
	fn_set_ui_object_text[total->type](total, text);
}

// FUNCTION: 0x4ae900
void set_competition_details_leader_board_titles(void)
{
	UI_OBJECT *obj;

	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_ROUND_NAME_HEADER_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, 0x2ae);
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_PLACE_HEADER_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"COMPETITION_TABLE_COLUMN_TYPE_POINTS_HEADER_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, 0x2df);
	fn_set_ui_object_drawable[obj->type](obj, 1);
}

// FUNCTION: 0x4ae980
void update_competition_details_texts(DATABASE_COMPETITION *competition)
{
	int i;

	for (i = 1; i < NUM_COMPETITION_DETAIL_TYPES; i++)
	{
		switch (i)
		{
			case COMPETITION_DETAIL_TYPE_AVAILABLE_TO_WIN:
				set_competition_details_rewards(i, competition);
				break;
			case COMPETITION_DETAIL_TYPE_VEHICLE:
				set_competition_details_vehicle(i, competition);
				break;
			default:
#line 1139 "\fr3\source\ui\ui_scrns\ui_cmpds.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid Competition Detail Type %d", i);
		}
	}
}

// FUNCTION: 0x4ae9e0
void set_competition_details_vehicle(int type, DATABASE_COMPETITION *competition)
{
	UI_OBJECT *obj;
	wchar_t text[64];
	DATABASE_CAR *car;
	int group;

	obj = competition_detail[type];
	car = competition->car_type;
	group = car->car_group_type;
	safe_swprintf(text, 64, L"%s", get_text(car_group_info[group].car_group_enum));
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4aea70
void set_competition_details_rewards(int type, DATABASE_COMPETITION *competition)
{
	UI_OBJECT *obj = competition_detail[type];
	int id = get_gameflow_current_competition_id();
	int new_line;
	int count;
	void *goal;
	REWARD *reward;
	LINKED_LIST *car_database;
	DATABASE_CAR *car;
	LINKED_LIST_ELEMENT *objective;
	wchar_t text[256];

	safe_swprintf(text, 256, L"%s", L"");
	goal = find_next_goal(&objective, 0, GOAL_TYPE_COMPETITION_POSITION, id, 1, 0);
	if (goal)
	{
		count = 0;
		reward = get_next_goal_reward(objective, 0, goal, 0);
		new_line = 0;
		while (reward)
		{
			if (new_line)
			{
				new_line = 0;
				safe_swprintf(text, 256, L"%s\n", text);
			}
			switch (reward->type)
			{
				case REWARD_TYPE_CUP:
					if (!get_reward_unlocked(reward->type, id))
					{
						safe_swprintf(text, 256, L"%s%s", text, get_text(0x4aa));
						new_line = 1;
						count++;
					}
					break;
				case REWARD_TYPE_LIVERY:
					if (!get_reward_unlocked(reward->type, reward->value))
					{
						car_database = get_car_database();
						car = (DATABASE_CAR *)(get_linked_list_element_from_id(car_database, reward->value) + 1);
						if (get_reward_unlocked(REWARD_TYPE_CAR, reward->value))
						{
							safe_swprintf(text, 256, L"%s%s %s", text, get_text(car->text_enum), get_text(0x497));
							new_line = 1;
							count++;
						}
					}
					break;
				case REWARD_TYPE_CAR:
					if (!get_reward_unlocked(reward->type, reward->value))
					{
						car_database = get_car_database();
						car = (DATABASE_CAR *)(get_linked_list_element_from_id(car_database, reward->value) + 1);
						if (!get_reward_unlocked(REWARD_TYPE_LIVERY, reward->value) && car->number_of_liveries > 1)
							safe_swprintf(text, 256, L"%s%s + %s", text, get_text(car->short_text_enum), get_text(0x497));
						else
							safe_swprintf(text, 256, L"%s%s", text, get_text(car->short_text_enum));
						new_line = 1;
						count++;
					}
					break;
				case REWARD_TYPE_CHALLENGE:
				case REWARD_TYPE_COMPETITION:
				case REWARD_TYPE_GAME_MODE:
				case REWARD_TYPE_MOVIE:
				case REWARD_TYPE_PICTURE_PACK:
				case REWARD_TYPE_SHIELD:
				case REWARD_TYPE_TOKEN:
				case REWARD_TYPE_TRACK:
				case REWARD_TYPE_TROPHY:
					break;
				default:
#line 1654 "\fr3\source\ui\ui_scrns\ui_cmpds.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("ui_cmpds.c : invalid reward type");
			}
			reward = get_next_goal_reward(objective, reward, goal, 0);
		}
		if (!count)
			safe_swprintf(text, 256, L"%s", get_text(0x1d2));
	}
	fn_set_ui_object_text[obj->type](obj, text);
}

// FUNCTION: 0x4aed00
void competition_details_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_HEADER_TEXT_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	reset_time_values(obj);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_LIST_BOX_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	reset_time_values(obj);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_FOOTER_TEXT_AREA");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	reset_time_values(obj);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_BODY_GRAPHIC");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(comp_details_screen_ptr, L"TABLE_BODY_GRAPHIC_CENTRE");
	fn_set_ui_object_drawable[obj->type](obj, 1);
}

// FUNCTION: 0x4aedc0
UI_OBJECT *get_ui_competition_details_screen(void)
{
	return comp_details_screen_ptr;
}

// FUNCTION: 0x4aede0
void get_competition_place_text(int place, wchar_t *text, int size)
{
	switch (place)
	{
		case 1:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c3), get_text(0x2cd));
			break;
		case 2:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c4), get_text(0x2cb));
			break;
		case 3:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c5), get_text(0x2cc));
			break;
		case 4:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c6), get_text(0x2ce));
			break;
		case 5:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c7), get_text(0x2ce));
			break;
		case 6:
			safe_swprintf(text, size, L"%s%s", get_text(0x2c8), get_text(0x2ce));
			break;
		default:
			safe_swprintf(text, size, L"-");
	}
}

// FUNCTION: 0x4aee90
void initialise_competition_details_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_C, 0), EVENT_TYPE_PRESSED,
		competition_details_table_pressed, 0);
}

// FUNCTION: 0x4aeec0
void competition_details_table_pressed(EVENT *event)
{
	UI_OBJECT *view = get_ui_object(comp_details_screen_ptr, L"VIEW_LEADER_BOARD_TEXT");

	get_ui_object(comp_details_screen_ptr, L"TABLE_DIFFICULTY");
	if (competition_details_table_type == TABLE_ROUNDS)
	{
		competition_details_table_type = TABLE_LEADER_BOARD;
		fn_set_ui_object_text_enum[view->type](view, 0x499);
	}
	else
	{
		competition_details_table_type = TABLE_ROUNDS;
		fn_set_ui_object_text_enum[view->type](view, 0x2e0);
	}
	start_competition_details_animation(1);
	set_ui_object_time_function(get_ui_object(comp_details_screen_ptr, L"TABLE_HEADER_TEXT_AREA"),
		competition_details_animation_time_function);
}

// FUNCTION: 0x4aef50
void start_competition_details_animation(int forward)
{
	int increment_type = forward ? 1 : 0;
	UI_OBJECT *area[3];
	int i;

	area[0] = get_ui_object(comp_details_screen_ptr, L"TABLE_HEADER_TEXT_AREA");
	area[1] = get_ui_object(comp_details_screen_ptr, L"TABLE_LIST_BOX_AREA");
	area[2] = get_ui_object(comp_details_screen_ptr, L"TABLE_FOOTER_TEXT_AREA");
	for (i = 0; i < 3; i++)
	{
		set_ui_object_t_value_increment_type(area[i], increment_type);
		internal_reset_time_values(area[i]);
	}
}

// FUNCTION: 0x4aefc0
void competition_details_animation_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	start_competition_details_animation(0);
	update_competition_details();
}
