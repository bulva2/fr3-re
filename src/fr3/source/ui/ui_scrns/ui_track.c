/* \fr3\source\ui\ui_scrns\ui_track.c: the track select screen (UI\TRACK.UI): first a track group is chosen, then one of its tracks. The
   highlighted track's ribbon and its high scores, one car group after another, are shown next to them. File name and some of
   the functions' names are FR2's, the rest ours. Original range 0x4c41e0-0x4c5b9c. */

#include <math.h>
#include <string.h>
#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include <db_game.h>
#include <db_track.h>
#include "../../database/db_car.h"
#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <colour.h>
#include <as_spch.h>
#include <snd_init.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_attrs.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_funcs.h>
#include <gf_funcs.h>

#define NUM_TRACK_ROWS 1
#define NUM_TRACK_COLUMNS 6
#define REWARD_TYPE_TRACK 11
#define UI_DATA_TRACK 0x44

extern LINKED_LIST *get_track_database(void);
extern int get_car_short_text_enum(int car_name_enum);
extern int get_reward_unlocked(int type, int index);
extern void get_ribbon_graphic_filename(DATABASE_TRACK *track_data, char *filename, RGB_COLOUR *colour);
extern void get_time_wstring(float time, wchar_t *string);
extern void draw_texture_graphic_virtual(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void get_texture_graphic_source_virtual_dimensions(void *graphic, float *x_size, float *y_size, int virtual_size);
extern int get_last_ui_module_move_type(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_mode_element(void);								/* selected game type */
extern LINKED_LIST_ELEMENT *get_gameflow_current_car_element(int player);						/* selected car */

void track_notify_function(UI_OBJECT *obj, int arg);
void show_track_groups(void);
void leave_track_groups(void);
void track_group_highlighted_function(UI_OBJECT *obj, int arg);
void track_group_select_function(UI_OBJECT *obj, int arg);
void start_track_selection(void);
void track_matrix_time_function(UI_OBJECT *obj, int arg);
void show_tracks(void);
void finish_track_selection(void);
void track_outro_finished(void);
void track_icon_outro_time_function(UI_OBJECT *obj, int arg);
void track_highlighted_function(UI_OBJECT *obj, int arg);
void track_select_function(UI_OBJECT *obj, int arg);
void track_select_events(void);
void track_back_event(EVENT *event);
void track_glow_notify_function(UI_OBJECT *obj, int arg);
void track_draw_function(UI_OBJECT *obj, int arg);
void track_high_scores_start_time_function(UI_OBJECT *obj, int arg);
void show_track_high_scores(int car_group);
void track_high_scores_time_function(UI_OBJECT *obj, int arg);
void reset_track_high_scores(void);
void set_track_high_scores_drawable(int drawable);

UI_OBJECT *track_screen = 0;
UI_OBJECT *track_unlock_text = 0;
UI_OBJECT *track_group_menu_bar = 0;
UI_OBJECT *track_info_menu_bar = 0;
UI_OBJECT *track_name = 0;
UI_OBJECT *track_glow = 0;
UI_OBJECT *track_group_window = 0;
UI_OBJECT *track_matrix_window = 0;
UI_OBJECT *track_info_window = 0;
UI_OBJECT *track_high_score_area = 0;
UI_OBJECT *track_high_score_timer = 0;
int track_group_locked = 0;
int track_outro_finished_flag = 0;
int track_icon_outro_finished_flag = 0;
int selected_track_group = 0;
void *track_ribbon_back = 0;
void *track_ribbon = 0;
LINKED_LIST_ELEMENT *selected_track = 0;
DATABASE_TRACK *selected_track_data = 0;
int track_high_score_car_group = 1;

UI_OBJECT *track_icon[NUM_TRACK_ROWS][NUM_TRACK_COLUMNS];
int highlighted_track_group;
RGB_COLOUR highlighted_ribbon_col;
UI_OBJECT *track_group_button[NUM_TRACK_GROUP_TYPES];

// FUNCTION: 0x4c41e0
void initialise_ui_track_select_screens(void)
{
	int number;
	int row;
	int column;
	int i;
	float y;
	float x;

	selected_track_group = 0;
	selected_track_data = 0;
	track_screen = get_screen_ui_object(L"UI\\TRACK.UI");
	fn_set_ui_object_notify_on[track_screen->type](track_screen, 3);
	fn_set_ui_object_function[track_screen->type](track_screen, track_notify_function);
	fn_set_ui_object_draw_function[track_screen->type](track_screen, track_draw_function);
	track_matrix_window = get_ui_object(track_screen, L"MATRIXWINDOW");
	track_group_window = get_ui_object(track_screen, L"GROUPWINDOW");
	track_group_menu_bar = get_ui_object(track_group_window, L"MENUBAR");
	track_info_window = get_ui_object(track_screen, L"TRACKINFOWINDOW");
	track_info_menu_bar = get_ui_object(track_info_window, L"MENUBAR");
	track_unlock_text = get_ui_object(track_screen, L"UNLOCKTEXT");
	track_name = get_ui_object(track_screen, L"TRACKNAME");
	for (i = 0; i < NUM_TRACK_GROUP_TYPES; i++)
		track_group_button[i] = 0;
	track_glow = create_ui_object(UI_TYPE_BUTTON,
		ui_attr_parent, track_matrix_window,
		ui_attr_object_id, L"GLOWBUTTON",
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_size_start, 0.139063, 0.272917,
		ui_attr_size_end, 8.139063, 8.272917,
		ui_attr_colour_start, 0xff, 0xff, 0, 0,
		ui_attr_colour_end, 0xff, 0xff, 0, 0xff,
		ui_attr_time_length, 0.166667,
		ui_attr_stretch_graphic, 1,
		ui_attr_texture_graphic_enum, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\CARGLOW.PSD"),
		ui_attr_end);
	fn_set_ui_object_function[track_glow->type](track_glow, track_glow_notify_function);
	y = 0.552083f;
	for (row = 0; row < NUM_TRACK_ROWS; row++)
	{
		float x_size;
		float y_size;

		x = 0.073437f;
		for (column = 0; column < NUM_TRACK_COLUMNS; column++)
		{
			track_icon[row][column] = create_ui_object(UI_TYPE_BUTTON,
				ui_attr_parent, track_matrix_window,
				ui_attr_item_number, row * NUM_TRACK_COLUMNS + column,
				ui_attr_virtual_position_start, x, y - 0.4f,
				ui_attr_virtual_position_end, x, y,
				ui_attr_virtual_size, 0.139063, 0.272917,
				ui_attr_function, track_select_function,
				ui_attr_highlighted_function, track_highlighted_function,
				ui_attr_highlighted_position_start, x, y,
				ui_attr_highlighted_position_end, x - 2.0f, y - 2.0f,
				ui_attr_highlighted_size_start, 0.139063, 0.272917,
				ui_attr_highlighted_size_end, 4.139063, 4.272917,
				ui_attr_stretch_graphic, 1,
				ui_attr_offset_time, column * 0.033333,
				ui_attr_time_length, 0.133333,
				ui_attr_end);
			x_size = (float)floor(fn_get_ui_object_x_size[track_icon[row][column]->type](track_icon[row][column])) + 5.0f;
			/* source uncertain (docs/uncertain-matches.md): this test compiles to nothing, but ends the compiler's block here */
			if (row) { }
			x_size /= get_screen_width(main_screen);
			x += x_size;
			if (column >= 1)
			{
				fn_set_ui_object_right_connection[track_icon[row][column - 1]->type](track_icon[row][column - 1], track_icon[row][column]);
				fn_set_ui_object_left_connection[track_icon[row][column]->type](track_icon[row][column], track_icon[row][column - 1]);
			}
		}
		y_size = (float)floor(fn_get_ui_object_y_size[track_icon[row][0]->type](track_icon[row][0])) + 5.0f;
		y_size /= get_screen_height(main_screen);
		y += y_size;
		fn_set_ui_object_right_connection[track_icon[row][column - 1]->type](track_icon[row][column - 1], track_icon[row][0]);
		fn_set_ui_object_left_connection[track_icon[row][0]->type](track_icon[row][0], track_icon[row][column - 1]);
		if (row >= 1)
		{
			for (column = 0; column < NUM_TRACK_COLUMNS; column++)
			{
				fn_set_ui_object_down_connection[track_icon[row - 1][column]->type](track_icon[row - 1][column], track_icon[row][column]);
				fn_set_ui_object_up_connection[track_icon[row][column]->type](track_icon[row][column], track_icon[row - 1][column]);
			}
		}
	}
	for (number = 0; number < NUM_TRACK_COLUMNS; number++)
	{
		fn_set_ui_object_down_connection[track_icon[row - 1][number]->type](track_icon[row - 1][number], track_icon[0][number]);
		fn_set_ui_object_up_connection[track_icon[0][number]->type](track_icon[0][number], track_icon[row - 1][number]);
	}
	track_high_score_area = get_ui_object(track_screen, L"HSC_TABLE_AREA");
	track_high_score_timer = get_ui_object(track_screen, L"HSC_TABLE_TIMER");
}

// FUNCTION: 0x4c4660
void track_notify_function(UI_OBJECT *obj, int arg)
{
	wchar_t name[32];
	UI_OBJECT *button;
	char found[NUM_TRACK_GROUP_TYPES];
	LINKED_LIST_ELEMENT *element;
	int number;
	int car_group;
	int row;
	int column;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	get_gameflow_next_race_setup();
	car_group = ((DATABASE_CAR *)(get_gameflow_current_car_element(0) + 1))->car_group_type;
	number = 1;
	if (selected_track)
	{
		DATABASE_TRACK *track = (DATABASE_TRACK *)((unsigned int)selected_track + sizeof(LINKED_LIST_ELEMENT));

		if (check_car_group_valid_track(car_group, track->track_group_type))
			selected_track_group = track->track_group_type;
		else
			selected_track_group = car_group_info[car_group].default_track_type;
		selected_track_data = track;
	}
	else
	{
		selected_track_group = car_group_info[car_group].default_track_type;
		selected_track_data = 0;
	}
	memset(found, 0, sizeof(found));
	element = get_track_database()->first_element;
	while (element)
	{
		DATABASE_TRACK *track = (DATABASE_TRACK *)(element + 1);
		int track_group;
		DATABASE_CAR *car;
		DATABASE_GAMEPLAY *game;
		int game_valid;
		int car_valid;

		if (track->reverse)
		{
			element = element->next;
			continue;
		}
		track_group = track->track_group_type;
		car = (DATABASE_CAR *)(get_gameflow_current_car_element(0) + 1);
		game = (DATABASE_GAMEPLAY *)(get_gameflow_current_mode_element() + 1);
		game_valid = 1;
		car_valid = check_car_group_valid_track(car->car_group_type, track_group);
		if ((game->game_type == GAME_TYPE_SECONDS_OUT || game->game_type == GAME_TYPE_DRIVING_SKILLS)
			&& (track_group == 1 || track_group == 6))
			game_valid = 0;
		if (!found[track_group])
		{
			found[track_group] = 1;
			safe_swprintf(name, 32, L"BUTTON%d", number);
			button = get_ui_object(track_screen, name);
			track_group_button[track_group] = button;
			fn_set_ui_object_font_colour[button->type](button, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_disabled[button->type](button, 0);
			fn_set_ui_object_drawable[button->type](button, 1);
			fn_set_ui_object_item_number[button->type](button, track_group);
			fn_set_ui_object_function[button->type](button, track_group_select_function);
			fn_set_ui_object_highlighted_function[button->type](button, track_group_highlighted_function);
			fn_set_ui_object_text_enum[button->type](button, track_group_type_text_enums[track_group]);
			if (!car_valid || !game_valid)
				fn_set_ui_object_font_colour[button->type](button, ui_disabled_colour.r, ui_disabled_colour.g, ui_disabled_colour.b, ui_disabled_colour.a);
			fn_set_ui_object_disabled[button->type](button, 0);
			number++;
		}
		element = element->next;
	}
	set_ui_selected_object(track_group_button[selected_track_group]);
	for (row = 0; row < NUM_TRACK_ROWS; row++)
	{
		for (column = 0; column < NUM_TRACK_COLUMNS; column++)
			fn_set_ui_object_position_t_value_increment_type[track_icon[row][column]->type](track_icon[row][column], 0);
	}
	if (get_last_ui_module_move_type() == 1)
		start_track_selection();
	else
		show_track_groups();
}

// FUNCTION: 0x4c4920
UI_OBJECT *get_ui_track_select_screen(void)
{
	return track_screen;
}

// FUNCTION: 0x4c4930
void show_track_groups(void)
{
	fn_set_ui_object_drawable[track_group_window->type](track_group_window, 1);
	fn_set_ui_object_drawable[track_info_window->type](track_info_window, 0);
	fn_set_ui_object_drawable[track_glow->type](track_glow, 0);
	fn_set_ui_object_virtual_y[track_matrix_window->type](track_matrix_window, -0.4f);
	fn_set_ui_object_texture_graphic_enum[track_screen->type](track_screen, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADY.PSD"));
	reset_ui_object(track_screen);
	set_ui_selected_object(track_group_button[selected_track_group]);
	initialise_screen(track_screen, 0x1bd, 1, 1);
	initialise_help_bar_system(track_screen, 0x60d);
	set_ui_object_t_value_increment_type(track_group_button[selected_track_group], 0);
	fn_set_ui_object_drawable[track_high_score_area->type](track_high_score_area, 0);
	set_ui_object_time_function(track_high_score_timer, 0);
	set_ui_object_time_function(track_icon[0][NUM_TRACK_COLUMNS - 1], 0);
}

// FUNCTION: 0x4c4a20
void leave_track_groups(void)
{
	start_screen_select_animation(track_group_window);
	set_screen_animation_callback(start_track_selection);
}

// FUNCTION: 0x4c4a40
void track_group_highlighted_function(UI_OBJECT *obj, int arg)
{
	char filename[64];
	LINKED_LIST_ELEMENT *element;
	UI_OBJECT *wrong_car;
	UI_OBJECT *text;
	DATABASE_CAR *car;
	DATABASE_GAMEPLAY *game;
	int track_group;
	int graphic;
	int row;
	int column;

	if (arg)
		return;
	track_group_locked = 0;
	row = 0;
	column = 0;
	track_group = fn_get_ui_object_item_number[obj->type](obj);
	element = get_track_database()->first_element;
	row = 0;
	column = 0;
	for (; element; element = element->next)
	{
		DATABASE_TRACK *track = (DATABASE_TRACK *)(element + 1);
		int group = track->track_group_type;

		if (group == track_group)
		{
			fn_set_ui_object_drawable[track_icon[row][column]->type](track_icon[row][column], 1);
			fn_set_ui_object_item_number[track_icon[row][column]->type](track_icon[row][column], (int)element);
			safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\TRACKS\\%s.PSD", track->icon_filename);
			graphic = get_texture_graphic_enum_from_filename(filename);
			fn_set_ui_object_texture_graphic_enum[track_icon[row][column]->type](track_icon[row][column], graphic);
			if (get_reward_unlocked(REWARD_TYPE_TRACK, element->element_id))
			{
				fn_set_ui_object_colour[track_icon[row][column]->type](track_icon[row][column], 0xff, 0xff, 0xff, 0xff);
				fn_set_ui_object_highlighted_colour[track_icon[row][column]->type](track_icon[row][column], 0xff, 0xff, 0xff, 0xff);
			}
			else
			{
				fn_set_ui_object_colour[track_icon[row][column]->type](track_icon[row][column], 0x60, 0x60, 0x60, 0xff);
				fn_set_ui_object_highlighted_colour[track_icon[row][column]->type](track_icon[row][column], 0x60, 0x60, 0x60, 0xff);
			}
			reset_time_values(track_icon[row][column]);
			row++;
			if (row >= NUM_TRACK_ROWS)
			{
				row = 0;
				column++;
			}
		}
	}
	while (column < NUM_TRACK_COLUMNS)
	{
		fn_set_ui_object_texture_graphic_enum[track_icon[row][column]->type](track_icon[row][column], 0);
		fn_set_ui_object_drawable[track_icon[row][column]->type](track_icon[row][column], 0);
		fn_set_ui_object_item_number[track_icon[row][column]->type](track_icon[row][column], 0);
		row++;
		if (row >= NUM_TRACK_ROWS)
		{
			row = 0;
			column++;
		}
	}
	wrong_car = get_ui_object(track_screen, L"WRONGCAR");
	text = wrong_car;
	car = (DATABASE_CAR *)(get_gameflow_current_car_element(0) + 1);
	game = (DATABASE_GAMEPLAY *)(get_gameflow_current_mode_element() + 1);
	if (check_car_group_valid_track(car->car_group_type, track_group))
		fn_set_ui_object_drawable[wrong_car->type](wrong_car, 0);
	else
	{
		fn_set_ui_object_drawable[wrong_car->type](wrong_car, 1);
		if (track_group == 1 || track_group == 6)
			fn_set_ui_object_text[text->type](text, get_text(0x248));
		else
			fn_set_ui_object_text[wrong_car->type](wrong_car, get_text(0x247));
		track_group_locked = 1;
	}
	if ((game->game_type == GAME_TYPE_SECONDS_OUT || game->game_type == GAME_TYPE_DRIVING_SKILLS)
		&& (track_group == 1 || track_group == 6))
	{
		fn_set_ui_object_drawable[text->type](text, 1);
		fn_set_ui_object_text[text->type](text, get_text(0x514));
		track_group_locked = 1;
	}
	fn_set_ui_object_x_start[track_group_menu_bar->type](track_group_menu_bar, fn_get_ui_object_x_end[track_group_menu_bar->type](track_group_menu_bar));
	fn_set_ui_object_y_start[track_group_menu_bar->type](track_group_menu_bar, fn_get_ui_object_y_end[track_group_menu_bar->type](track_group_menu_bar));
	fn_set_ui_object_x_end[track_group_menu_bar->type](track_group_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[track_group_menu_bar->type](track_group_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(track_group_menu_bar);
}

// FUNCTION: 0x4c4df0
void track_group_select_function(UI_OBJECT *obj, int arg)
{
	if (!track_group_locked)
	{
		selected_track_group = fn_get_ui_object_item_number[obj->type](obj);
		play_application_speech_track_group(selected_track_group);
		leave_track_groups();
	}
	else
	{
		reset_ui_object(obj);
		ui_select_sound_effect = 9;
	}
	highlighted_track_group = fn_get_ui_object_item_number[obj->type](obj);
}

// FUNCTION: 0x4c4e50
void start_track_selection(void)
{
	push_events(consume_events, "Consume Events");
	fn_set_ui_object_texture_graphic_enum[track_screen->type](track_screen, get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADB.PSD"));
	fn_set_ui_object_drawable[track_glow->type](track_glow, 0);
	fn_set_ui_object_drawable[track_group_window->type](track_group_window, 0);
	fn_set_ui_object_virtual_y[track_matrix_window->type](track_matrix_window, 0.0f);
	set_ui_object_time_function(track_icon[0][0], track_matrix_time_function);
	set_ui_object_time_function(track_icon[0][NUM_TRACK_COLUMNS - 1], track_high_scores_start_time_function);
	reset_time_values(track_matrix_window);
}

// FUNCTION: 0x4c4ee0
void track_matrix_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	pop_events(consume_events);
	show_tracks();
}

// FUNCTION: 0x4c4f00
void show_tracks(void)
{
	int row;
	DATABASE_TRACK *track;
	LINKED_LIST_ELEMENT *old_track;
	int selected_track_valid;
	int selected;

	selected = 0;
	track = 0;
	fn_set_ui_object_drawable[track_info_window->type](track_info_window, 1);
	fn_set_ui_object_drawable[track_glow->type](track_glow, 1);
	reset_ui_object(track_screen);
	initialise_screen(track_info_window, 0x1bc, 1, 1);
	initialise_help_bar_system(track_screen, 0x1cf);
	push_overlay_events(track_select_events, "UI_TRACK step 1 event overlay");
	if (selected_track)
	{
		old_track = selected_track;
		track = (DATABASE_TRACK *)(old_track + 1);
	}
	else
		old_track = 0;
	selected_track_valid = 0;
	if (old_track && get_reward_unlocked(REWARD_TYPE_TRACK, old_track->element_id) && selected_track_group == track->track_group_type)
		selected_track_valid = 1;
	for (row = 0; row < NUM_TRACK_ROWS; row++)
	{
		int column;

		for (column = 0; column < NUM_TRACK_COLUMNS; column++)
		{
			LINKED_LIST_ELEMENT *element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[track_icon[row][column]->type](track_icon[row][column]);

			if (element)
			{
				if (selected_track_valid)
				{
					if (element == old_track)
					{
						set_ui_selected_object(track_icon[row][column]);
						selected = 1;
					}
				}
				else if (!selected && get_reward_unlocked(REWARD_TYPE_TRACK, element->element_id))
				{
					set_ui_selected_object(track_icon[row][column]);
					selected = 1;
				}
			}
		}
	}
	if (!selected)
		set_ui_selected_object(track_icon[0][0]);
	fn_set_ui_object_colour_offset_time[track_glow->type](track_glow, fn_get_ui_object_position_offset_time[get_ui_selected_object()->type](get_ui_selected_object()));
	reset_colour_time_values(track_glow);
	fn_set_ui_object_x_start[track_info_menu_bar->type](track_info_menu_bar, fn_get_ui_object_x_end[track_name->type](track_name));
	fn_set_ui_object_y_start[track_info_menu_bar->type](track_info_menu_bar, fn_get_ui_object_y_end[track_name->type](track_name));
	fn_set_ui_object_x_end[track_info_menu_bar->type](track_info_menu_bar, fn_get_ui_object_x_end[track_name->type](track_name));
	fn_set_ui_object_y_end[track_info_menu_bar->type](track_info_menu_bar, fn_get_ui_object_y_end[track_name->type](track_name));
}

// FUNCTION: 0x4c5130
void finish_track_selection(void)
{
	int row;
	int column;

	fn_set_ui_object_virtual_y[track_matrix_window->type](track_matrix_window, 0.4f);
	for (row = 0; row < NUM_TRACK_ROWS; row++)
	{
		for (column = 0; column < NUM_TRACK_COLUMNS; column++)
		{
			if (get_ui_selected_object() != track_icon[row][column])
			{
				fn_set_ui_object_colour_start[track_icon[row][column]->type](track_icon[row][column], 0xff, 0xff, 0xff, 0xff);
				fn_set_ui_object_colour_end[track_icon[row][column]->type](track_icon[row][column], 0xff, 0xff, 0xff, 0);
				reset_time_values(track_icon[row][column]);
			}
			else
			{
				fn_set_ui_object_position_t_value_increment_type[track_icon[row][column]->type](track_icon[row][column], 1);
				reset_time_values(track_icon[row][column]);
				track_icon[row][column]->data.basic->animating_flag[UI_TIME_POSITION] = 0;
				fn_set_ui_object_virtual_y[track_glow->type](track_glow, fn_get_ui_object_y_start[track_glow->type](track_glow) - 0.4f);
			}
		}
	}
	set_ui_selected_object(track_glow);
	start_screen_select_animation(track_info_window);
	set_screen_animation_callback(track_outro_finished);
	for (column = 0; column < NUM_TRACK_COLUMNS && fn_get_ui_object_drawable[track_icon[0][column]->type](track_icon[0][column]); column++);
	set_ui_object_time_function(track_icon[0][column - 1], track_icon_outro_time_function);
	track_outro_finished_flag = 0;
	track_icon_outro_finished_flag = 0;
}

// FUNCTION: 0x4c5280
void track_outro_finished(void)
{
	if (!track_icon_outro_finished_flag)
	{
		track_outro_finished_flag = 1;
		return;
	}
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4c52a0
void track_icon_outro_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	if (!track_outro_finished_flag)
	{
		track_icon_outro_finished_flag = 1;
		return;
	}
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4c52d0
void track_highlighted_function(UI_OBJECT *obj, int arg)
{
	char filename[128];
	LINKED_LIST_ELEMENT *element;
	float y;
	float x_size;
	float x;
	DATABASE_TRACK *track;
	float y_size;

	if (arg)
		return;
	element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	track = (DATABASE_TRACK *)(element + 1);
	selected_track_data = track;
	fn_get_ui_object_colour[obj->type](obj);
	if (get_reward_unlocked(REWARD_TYPE_TRACK, element->element_id))
	{
		fn_set_ui_object_text[track_unlock_text->type](track_unlock_text, L"");
		fn_set_ui_object_drawable[track_unlock_text->type](track_unlock_text, 0);
		fn_set_ui_object_colour[track_glow->type](track_glow, 0xff, 0xff, 0, 0xff);
		reset_track_high_scores();
		set_track_high_scores_drawable(1);
	}
	else
	{
		fn_set_ui_object_text[track_unlock_text->type](track_unlock_text, get_text(0x293));
		fn_set_ui_object_drawable[track_unlock_text->type](track_unlock_text, 1);
		fn_set_ui_object_colour[track_glow->type](track_glow, 0xff, 0, 0, 0xff);
		set_track_high_scores_drawable(0);
	}
	track_ribbon_back = get_texture_graphic_from_filename("GRAPHICS\\GAME\\RIBBONS\\RIBBAK.PSD");
	get_ribbon_graphic_filename(track, filename, &highlighted_ribbon_col);
	track_ribbon = get_texture_graphic_from_filename(filename);
	fn_set_ui_object_text_enum[track_name->type](track_name, track->text_enum);
	reset_time_values(track_name);
	x = (float)floor(fn_get_ui_object_highlighted_x_end[obj->type](obj) * get_screen_width(main_screen));
	y = (float)floor(fn_get_ui_object_highlighted_y_end[obj->type](obj) * get_screen_height(main_screen));
	x_size = (float)floor(fn_get_ui_object_highlighted_x_size_end[obj->type](obj) * get_screen_width(main_screen));
	y_size = (float)floor(fn_get_ui_object_highlighted_y_size_end[obj->type](obj) * get_screen_height(main_screen));
	x -= 4.0f;
	y -= 4.0f;
	x_size += 8.0;
	y_size += 8.0;
	x += 0.05f;
	y += 0.05f;
	x_size += 0.05f;
	y_size += 0.05f;
	x /= get_screen_width(main_screen);
	y /= get_screen_height(main_screen);
	x_size /= get_screen_width(main_screen);
	y_size /= get_screen_height(main_screen);
	fn_set_ui_object_virtual_x[track_glow->type](track_glow, x);
	fn_set_ui_object_virtual_y[track_glow->type](track_glow, y);
	fn_set_ui_object_virtual_x_size[track_glow->type](track_glow, x_size);
	fn_set_ui_object_virtual_y_size[track_glow->type](track_glow, y_size);
	reset_position_time_values(track_glow);
	reset_size_time_values(track_glow);
	change_draw_order_to_draw_last(track_glow);
	change_draw_order_to_draw_last(obj);
	selected_track = element;
}

// FUNCTION: 0x4c5630
void track_select_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST_ELEMENT *element;

	if (get_screen_animation_callback())
		return;
	element = (LINKED_LIST_ELEMENT *)fn_get_ui_object_item_number[obj->type](obj);
	if (!get_reward_unlocked(REWARD_TYPE_TRACK, element->element_id))
	{
		ui_select_sound_effect = 9;
		return;
	}
	add_ui_data_item_int(get_ui_data_output_ptr(), UI_DATA_TRACK, (int)element);
	play_application_direct_speech(0x7e);
	fn_set_ui_object_drawable[track_high_score_area->type](track_high_score_area, 0);
	set_ui_object_time_function(track_high_score_timer, 0);
	set_ui_object_time_function(track_icon[0][NUM_TRACK_COLUMNS - 1], 0);
	finish_track_selection();
}

// FUNCTION: 0x4c56c0
void track_select_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE, 0), EVENT_TYPE_PRESSED, track_back_event, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_JOYSTICK, 9, 1, 0), EVENT_TYPE_PRESSED, track_back_event, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_BACK, 0), EVENT_TYPE_PRESSED, track_back_event, 0);
}

// FUNCTION: 0x4c5740
void track_back_event(EVENT *event)
{
	pop_events(track_select_events);
	show_track_groups();
	play_application_2d_sound_effect(2);
}

// FUNCTION: 0x4c5760
void track_glow_notify_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4c5770
void track_draw_function(UI_OBJECT *obj, int arg)
{
	float back_x_size;
	float back_y_size;
	float x;
	float y;
	float x_size;
	float y_size;

	if (!fn_get_ui_object_drawable[track_info_window->type](track_info_window))
		return;
	if (fn_get_ui_object_drawable[track_unlock_text->type](track_unlock_text))
		return;
	get_texture_graphic_source_virtual_dimensions(track_ribbon_back, &back_x_size, &back_y_size, 1);
	get_texture_graphic_source_virtual_dimensions(track_ribbon, &x_size, &y_size, 1);
	x = (back_x_size - x_size) * 0.5f + 0.082f;
	y = (back_y_size - y_size) * 0.5f + 0.216667f;
	draw_texture_graphic_virtual(x, y, x + x_size, y + y_size, track_ribbon, highlighted_ribbon_col);
}

// FUNCTION: 0x4c5840
void track_high_scores_start_time_function(UI_OBJECT *obj, int arg)
{
	int unlocked;

	set_ui_object_time_function(obj, 0);
	unlocked = get_reward_unlocked(REWARD_TYPE_TRACK, selected_track_data->track_id);
	set_track_high_scores_drawable(0);
	if (unlocked)
		set_track_high_scores_drawable(1);
	if (highlighted_track_group != 1 && highlighted_track_group != 6)
	{
		track_high_score_car_group = 1;
		show_track_high_scores(track_high_score_car_group);
		set_ui_object_time_function(track_high_score_timer, track_high_scores_time_function);
	}
	else
	{
		track_high_score_car_group = 3;
		show_track_high_scores(track_high_score_car_group);
	}
	reset_time_values(track_high_score_timer);
}

// FUNCTION: 0x4c58e0
void show_track_high_scores(int car_group)
{
	UI_OBJECT *title;
	UI_OBJECT *car_list;
	int i;
	wchar_t text[128];
	TRACK_HIGHSCORES *track_highscores;
	RGB_COLOUR colour;
	TRACK_HIGHSCORES *highscores;
	UI_OBJECT *time_list;
	UI_OBJECT *name_list;
	wchar_t *group_name;

	track_highscores = selected_track_data->highscores;
	highscores = &track_highscores[car_group];
	group_name = get_text(car_group_info[car_group].car_group_enum);
	safe_swprintf(text, 128, L"%s : %s", get_text(0x381), group_name);
	title = get_ui_object(track_high_score_area, L"VEHICLE_CLASS_TXT");
	fn_set_ui_object_text[title->type](title, text);
	name_list = get_ui_object(track_high_score_area, L"NAME_LIST");
	car_list = get_ui_object(track_high_score_area, L"CAR_LIST");
	time_list = get_ui_object(track_high_score_area, L"TIME_LIST");
	ui_object_destroy_list_items(name_list);
	ui_object_destroy_list_items(car_list);
	ui_object_destroy_list_items(time_list);
	colour.r = 0xcc;
	colour.g = 0xcc;
	colour.b = 0xcc;
	colour.a = 0xff;
	for (i = 0; i < NUMBER_OF_HIGHSCORES; i++)
	{
		HIGHSCORE_ITEM *item;

		item = &highscores->items[i];
		if (item->valid)
		{
			float time;
			UI_OBJECT *obj;

			obj = add_to_pop_up_list(item->name, name_list, 0, 0, 2, colour);
			fn_set_ui_object_font_colour_start[obj->type](obj, 0xcc, 0xcc, 0xcc, 0);
			safe_swprintf(text, 128, L"%s", get_text(get_car_short_text_enum(item->car_name_enum)));
			obj = add_to_pop_up_list(text, car_list, 0, 0, 2, colour);
			fn_set_ui_object_font_colour_start[obj->type](obj, 0xcc, 0xcc, 0xcc, 0);
			time = item->score * 0.001f;
			get_time_wstring(time, text);
			obj = add_to_pop_up_list(text, time_list, 0, 0, 2, colour);
			fn_set_ui_object_font_colour_start[obj->type](obj, 0xcc, 0xcc, 0xcc, 0);
		}
	}
}

// FUNCTION: 0x4c5ab0
void track_high_scores_time_function(UI_OBJECT *obj, int arg)
{
	if (highlighted_track_group == 1 || highlighted_track_group == 6)
	{
		set_ui_object_time_function(obj, 0);
		return;
	}
	reset_time_values(obj);
	if (track_high_score_car_group == 5)
		track_high_score_car_group = 1;
	else
		track_high_score_car_group++;
	show_track_high_scores(track_high_score_car_group);
	reset_time_values(track_high_score_area);
}

// FUNCTION: 0x4c5b10
void reset_track_high_scores(void)
{
	reset_time_values(track_high_score_timer);
	reset_time_values(track_high_score_area);
	if (highlighted_track_group != 1 && highlighted_track_group != 6)
		track_high_score_car_group = 1;
	show_track_high_scores(track_high_score_car_group);
}

// FUNCTION: 0x4c5b50
void set_track_high_scores_drawable(int drawable)
{
	fn_set_ui_object_drawable[track_high_score_area->type](track_high_score_area, drawable);
	if (drawable)
	{
		set_ui_object_time_function(track_high_score_timer, track_high_scores_time_function);
		reset_time_values(track_high_score_timer);
	}
	else
		set_ui_object_time_function(track_high_score_timer, 0);
}
