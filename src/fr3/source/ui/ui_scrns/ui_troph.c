/* \fr3\source\ui\ui_scrns\ui_troph.c: the trophy room (UI\TROPH.UI): the challenge shields, challenge tokens, competition cups and racing
   trophies the driver has won. Choosing one of the four sets fills the screen with it; the highlighted one is shown as a 3D model. File
   name and two of the functions' names are FR2's, the rest ours. Original range 0x4c5c20-0x4c7f4c. */

#include <string.h>
#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include "../../database/db_car.h"
#include <db_comp.h>
#include <frametime.h>
#include <matrix.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_3d.h>
#include <ui_sys.h>
#include <ui_init.h>

#define NUM_SHIELDS 7
#define NUM_TOKENS 28
#define NUM_CUPS 14
#define NUM_TROPHIES 3
#define NUM_TOKENS_PER_THEME 4
#define MAX_ICONS 30

#define REWARD_TYPE_CUP 4
#define REWARD_TYPE_SHIELD 9
#define REWARD_TYPE_TOKEN 10
#define REWARD_TYPE_TROPHY 12

#define RAD(degrees) ((degrees) * 0.017453292f)
#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef enum
{
	TROPHY_SET_INVALID,
	TROPHY_SET_SHIELDS,
	TROPHY_SET_TOKENS,
	TROPHY_SET_CUPS,
	TROPHY_SET_TROPHIES,
	NUM_TROPHY_SETS
} TROPHY_SETS;

typedef enum
{
	TROPHY_SCREEN_STATE_INVALID,
	TROPHY_SCREEN_STATE_MENU,
	TROPHY_SCREEN_STATE_ICONS
} TROPHY_SCREEN_STATES;

typedef struct
{
	char *filename;
	int car_id;
	int text;
} TROPHY_TOKEN;

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

extern int main_screen;

extern LINKED_LIST *get_car_database(void);
extern int get_current_driver_profile_index(void);
extern int get_profile_reward_unlocked(int type, int profile, int index);
extern int get_info_strip_shown(void);
extern void set_info_strip_position(float y);
extern void show_info_strip(wchar_t *title, wchar_t *message, int reset);
extern void hide_info_strip(void);
extern int stricmp(const char *a, const char *b);
extern OBJECT_3D_BOUNDS *func_43e200(object_3d_id_number id);
extern char *get_reward_filename(int reward_type, int index);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3990(UI_OBJECT *screen, int a);
extern void func_4a3d80(void (*function)(void));
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

UI_OBJECT *trophy_button[NUM_TROPHY_SETS];
UI_3D_OBJECT *trophy_3d_object;

void trophy_notify_function(UI_OBJECT *obj, int arg);
void trophy_button_highlighted_function(UI_OBJECT *obj, int arg);
void trophy_button_select_function(UI_OBJECT *obj, int arg);
void enter_trophy_icons(void);
void leave_trophy_icons(UI_OBJECT *obj, int arg);
void trophy_icon_highlighted_function(UI_OBJECT *obj, int arg);
void trophy_icon_select_function(UI_OBJECT *obj, int arg);
void initialise_trophy_buttons(void);
void set_trophy_buttons_drawable(int drawable);
void initialise_trophy_icons(void);
void create_trophy_icons(UI_OBJECT *icon, int number, int row_length, wchar_t *id, float x_offset, float y_offset);
void show_trophy_set(UI_OBJECT *obj);
void set_token_icons_drawable(int drawable);
void set_shield_icons_drawable(int drawable);
void set_cup_icons_drawable(int drawable);
void set_trophy_icons_drawable(int drawable);
void set_trophy_icons_y_start(wchar_t *id, int number);
void move_trophy_icons(int direction, wchar_t *id, int number);
void get_trophy_set_icons(wchar_t *id, int *number);
void connect_trophy_icons(UI_OBJECT **icons, int rows, int row_length, int remainder);
void set_trophy_icon_highlighted(UI_OBJECT *obj, int highlighted);
void set_trophy_icon_graphics(void);
void set_trophy_icon_colours(void);
void start_trophy_set_icons(void);
void start_trophy_icons_intro(void);
void start_trophy_menu_intro(void);
void trophy_3d_object_loaded_function(UI_3D_OBJECT *object);
void trophy_3d_object_draw_function(UI_3D_OBJECT *object);
void set_trophy_background_size(wchar_t *id, int first, int last);
void trophy_icons_intro_finished(UI_OBJECT *obj, int arg);
void initialise_trophy_tokens(void);
void find_trophy_icons(void);
int get_trophy_icon_index(UI_OBJECT *obj);
int get_trophy_icon_text(UI_OBJECT *obj);

UI_OBJECT *trophy_highlighted_icon = 0;
UI_OBJECT *trophy_screen = 0;
int trophy_set = TROPHY_SET_INVALID;
int trophy_set_is_tokens = 0;
int trophy_names[NUM_TROPHIES] = { 0x4fe, 0x4ff, 0x500 };
int trophy_screen_state = TROPHY_SCREEN_STATE_MENU;
UI_OBJECT *trophy_selected_button = 0;
UI_OBJECT *trophy_saved_object = 0;
int trophy_saved_state = TROPHY_SCREEN_STATE_MENU;

int cup_names[NUM_CUPS];
TROPHY_TOKEN tokens[NUM_TOKENS];
UI_OBJECT *token_icon[NUM_TOKENS];
UI_OBJECT *cup_icon[NUM_CUPS];
UI_OBJECT *trophy_icon[NUM_TROPHIES];
int shield_names[NUM_SHIELDS];
UI_OBJECT *shield_icon[NUM_SHIELDS];

// FUNCTION: 0x4c5c20
void initialise_ui_trophy_collection_screens(void)
{
	trophy_screen = get_screen_ui_object(L"UI\\TROPH.UI");
	fn_set_ui_object_notify_on[trophy_screen->type](trophy_screen, 3);
	fn_set_ui_object_function[trophy_screen->type](trophy_screen, trophy_notify_function);
	initialise_trophy_tokens();
	initialise_trophy_buttons();
	initialise_trophy_icons();
	trophy_3d_object = create_ui_3d_object(get_ui_object(trophy_screen, L"3D_SCENE_AREA"));
	find_trophy_icons();
}

// FUNCTION: 0x4c5c90
UI_OBJECT *get_ui_trophy_collection_screen(void)
{
	return trophy_screen;
}

// FUNCTION: 0x4c5ca0
void trophy_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		if (!trophy_selected_button)
			trophy_selected_button = trophy_button[TROPHY_SET_TOKENS];
		set_ui_selected_object(trophy_selected_button);
		func_4a2980(trophy_screen, 0x24e, 1, 1);
		set_ui_selected_object(trophy_selected_button);
		set_trophy_icon_colours();
		set_ui_3d_object_ambient_colour(trophy_3d_object, 200, 200, 200, 0xff);
		set_ui_3d_object_light_colour(trophy_3d_object, 200, 200, 200, 0xff);
		set_ui_3d_object_light_heading(trophy_3d_object, 130.0f);
	}
	else
	{
		trophy_saved_state = trophy_screen_state;
		if (trophy_screen_state == TROPHY_SCREEN_STATE_ICONS)
		{
			trophy_saved_object = get_ui_selected_object();
			leave_trophy_icons(0, 0);
		}
		else
			trophy_saved_object = 0;
	}
}

// FUNCTION: 0x4c5d70
void trophy_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	func_4a3da0(trophy_screen, obj, 0, 0, 0);
	show_trophy_set(obj);
	trophy_selected_button = obj;
}

// FUNCTION: 0x4c5da0
void trophy_button_select_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	trophy_screen_state = TROPHY_SCREEN_STATE_ICONS;
	trophy_set = fn_get_ui_object_item_number[obj->type](obj);
	start_trophy_set_icons();
	func_4a3d80(enter_trophy_icons);
	func_4a36b0(trophy_screen);
}

// FUNCTION: 0x4c5de0
void enter_trophy_icons(void)
{
	UI_OBJECT *obj;

	func_4a3d80(0);
	func_4a3990(trophy_screen, 1);
	obj = get_ui_selected_object();
	fn_set_ui_object_highlighted_font_colour_end[obj->type](obj, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, 0xff);
	fn_set_ui_object_highlighted_colour_end[obj->type](obj, ui_highlighted_text_colour_cycle_to.r, ui_highlighted_text_colour_cycle_to.g,
		ui_highlighted_text_colour_cycle_to.b, 0xff);
	set_back_event_function_ptr(leave_trophy_icons);
	start_trophy_icons_intro();
}

/* Back to the menu. */
// FUNCTION: 0x4c5e80
void leave_trophy_icons(UI_OBJECT *obj, int arg)
{
	wchar_t name[32];
	UI_OBJECT *icon;

	set_back_event_function_ptr(0);
	trophy_screen_state = TROPHY_SCREEN_STATE_MENU;
	if (trophy_highlighted_icon)
	{
		if (get_info_strip_shown())
			hide_info_strip();
		if (fn_get_ui_object_item_number2[trophy_highlighted_icon->type](trophy_highlighted_icon))
		{
			set_trophy_icon_highlighted(trophy_highlighted_icon, 0);
			reset_ui_3d_object(trophy_3d_object);
		}
		trophy_highlighted_icon = 0;
	}
	switch (trophy_set)
	{
		case TROPHY_SET_SHIELDS:
			safe_swprintf(name, 32, L"SHIELD_ICON_%d", NUM_SHIELDS);
			icon = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_TOKENS:
			safe_swprintf(name, 32, L"TOKEN_ICON_%d", NUM_TOKENS / 2);
			icon = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_CUPS:
			safe_swprintf(name, 32, L"CUP_ICON_%d", NUM_CUPS / 2);
			icon = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_TROPHIES:
			safe_swprintf(name, 32, L"TROPHY_ICON_%d", NUM_TROPHIES);
			icon = get_ui_object(trophy_screen, name);
			break;
		default:
			icon = 0;
#line 452 "\fr3\source\ui\ui_scrns\ui_troph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_troph.c : Not a valid display mode");
			break;
	}
	set_ui_object_time_function(icon, 0);
	if (trophy_3d_object->draw_function)
		set_ui_3d_object_draw_function(trophy_3d_object, 0);
	start_trophy_menu_intro();
}

// FUNCTION: 0x4c5fb0
void trophy_icon_highlighted_function(UI_OBJECT *obj, int arg)
{
	int text;
	UI_OBJECT *title;
	UI_OBJECT *highlight;
	float x;
	float y;
	float x_size;
	float y_size;
	float x_border;
	float y_border;

	if (trophy_highlighted_icon && fn_get_ui_object_item_number2[trophy_highlighted_icon->type](trophy_highlighted_icon))
		set_trophy_icon_highlighted(trophy_highlighted_icon, 0);
	trophy_highlighted_icon = obj;
	text = get_trophy_icon_text(obj);
	title = get_ui_object(trophy_screen, L"TITLE");
	fn_set_ui_object_text_enum[title->type](title, text);
	highlight = get_ui_object(trophy_screen, L"ICON_HIGHLIGHT");
	if (fn_get_ui_object_item_number2[obj->type](obj))
	{
		if (get_info_strip_shown())
			hide_info_strip();
		set_trophy_icon_highlighted(obj, 1);
		fn_set_ui_object_colour[highlight->type](highlight, 0xff, 0xff, 0, 0xff);
		set_ui_3d_object_path(trophy_3d_object, "3ddata\\ui\\");
		set_ui_3d_object_loaded_function(trophy_3d_object, trophy_3d_object_loaded_function);
		set_ui_3d_object_name(trophy_3d_object, (char *)fn_get_ui_object_item_number[obj->type](obj), 0, 0);
		set_ui_3d_object_light_pitch(trophy_3d_object, 15.0f);
		set_ui_3d_object_ambient_colour(trophy_3d_object, 170, 170, 170, 0xff);
		set_ui_3d_object_light_colour(trophy_3d_object, 170, 170, 170, 0xff);
		trophy_3d_object->x = 10.0f;
	}
	else
	{
		set_info_strip_position(0.239583f);
		show_info_strip(get_text(0x1d3), get_text(0x59a), 1);
		fn_set_ui_object_colour[highlight->type](highlight, 0xff, 0, 0, 0xff);
		reset_ui_3d_object(trophy_3d_object);
	}
	x = fn_get_ui_object_virtual_x_end[obj->type](obj);
	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x_border = 2.0f / get_screen_width(main_screen);
	y_border = 2.0f / get_screen_height(main_screen);
	fn_set_ui_object_virtual_x[highlight->type](highlight, x - x_border);
	fn_set_ui_object_virtual_y[highlight->type](highlight, y - y_border);
	fn_set_ui_object_virtual_x_size[highlight->type](highlight, x_border * 2.0f + x_size);
	fn_set_ui_object_virtual_y_size[highlight->type](highlight, y_border * 2.0f + y_size);
}

// FUNCTION: 0x4c6240
void trophy_icon_select_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4c6250
void initialise_trophy_buttons(void)
{
	wchar_t *names[NUM_TROPHY_SETS] =
	{
		L"INVALID_BUTTON",
		L"CHALLENGE_SHIELDS_BUTTON",
		L"CHALLENGE_TOKENS_BUTTON",
		L"COMPETITION_CUPS_BUTTON",
		L"RACING_TROHIES_BUTTON"
	};
	int sets[NUM_TROPHY_SETS] =
	{
		TROPHY_SET_INVALID,
		TROPHY_SET_SHIELDS,
		TROPHY_SET_TOKENS,
		TROPHY_SET_CUPS,
		TROPHY_SET_TROPHIES
	};
	int i;

	for (i = 1; i < NUM_TROPHY_SETS; i++)
	{
		trophy_button[i] = get_ui_object(trophy_screen, names[i]);
		fn_set_ui_object_highlighted_function[trophy_button[i]->type](trophy_button[i], trophy_button_highlighted_function);
		fn_set_ui_object_function[trophy_button[i]->type](trophy_button[i], trophy_button_select_function);
		fn_set_ui_object_item_number[trophy_button[i]->type](trophy_button[i], sets[i]);
	}
}

// FUNCTION: 0x4c62e0
void set_trophy_buttons_drawable(int drawable)
{
	int i;

	for (i = 1; i < NUM_TROPHY_SETS; i++)
		fn_set_ui_object_drawable[trophy_button[i]->type](trophy_button[i], drawable);
}

// FUNCTION: 0x4c6310
void initialise_trophy_icons(void)
{
	UI_OBJECT *icon;

	icon = get_ui_object(trophy_screen, L"TOKEN_ICON_1");
	create_trophy_icons(icon, NUM_TOKENS, NUM_TOKENS / 2, L"TOKEN_ICON", 0.062538f, 0.079166f);
	icon = get_ui_object(trophy_screen, L"SHIELD_ICON_1");
	create_trophy_icons(icon, NUM_SHIELDS, NUM_SHIELDS, L"SHIELD_ICON", 0.1255f, 0.0f);
	icon = get_ui_object(trophy_screen, L"CUP_ICON_1");
	create_trophy_icons(icon, NUM_CUPS, NUM_CUPS / 2, L"CUP_ICON", 0.1266f, 0.1125f);
	icon = get_ui_object(trophy_screen, L"TROPHY_ICON_1");
	create_trophy_icons(icon, NUM_TROPHIES, NUM_TROPHIES, L"TROPHY_ICON", 0.3252f, 0.0f);
	set_trophy_icon_graphics();
}

/* Copies the first icon of a set, in rows. */
// FUNCTION: 0x4c63d0
void create_trophy_icons(UI_OBJECT *icon, int number, int row_length, wchar_t *id, float x_offset, float y_offset)
{
	float new_offset_time;
	float y;
	int remainder;
	int rows;
	int first;
	float offset_time;
	wchar_t name[128];
	int row;
	int i;
	UI_OBJECT *icons[MAX_ICONS];
	float x;
	int last;
	float new_x;
	int index;

	rows = number / row_length;
	remainder = number % row_length;
	if (remainder)
		rows++;
	first = 2;
	if (rows == 1 && remainder)
		last = remainder;
	else
		last = row_length;
	y = fn_get_ui_object_virtual_y_end[icon->type](icon);
	fn_set_ui_object_highlighted_function[icon->type](icon, trophy_icon_highlighted_function);
	index = 1;
	fn_set_ui_object_function[icon->type](icon, trophy_icon_select_function);
	icons[0] = icon;
	for (row = 0; row < rows; row++)
	{
		x = fn_get_ui_object_virtual_x[icon->type](icon);
		offset_time = fn_get_ui_object_position_offset_time[icon->type](icon);
		for (i = first; i <= last; i++)
		{
			UI_OBJECT *copy = copy_ui_object(icon);

			icons[index] = copy;
			fn_set_ui_object_highlighted_function[copy->type](copy, trophy_icon_highlighted_function);
			fn_set_ui_object_function[copy->type](copy, trophy_icon_select_function);
			fn_set_ui_object_parent[copy->type](copy, trophy_screen);
			safe_swprintf(name, 128, L"%s_%d", id, i);
			fn_set_ui_object_id[copy->type](copy, name);
			if (row == 0 || (row != 0 && i != first))
			{
				new_x = x + x_offset;
				new_offset_time = offset_time + 0.1f;
			}
			else
			{
				new_x = x;
				new_offset_time = offset_time;
			}
			fn_set_ui_object_virtual_x[copy->type](copy, new_x);
			fn_set_ui_object_virtual_y_end[copy->type](copy, y);
			set_ui_object_offset_time(copy, new_offset_time);
			index++;
			x = new_x;
			offset_time = new_offset_time;
		}
		first = last + 1;
		if (row == rows - 2 && remainder)
			last = first + (remainder - 1);
		else
			last = first + (row_length - 1);
		y += y_offset;
	}
	connect_trophy_icons(icons, rows, row_length, remainder);
}

// FUNCTION: 0x4c6650
void show_trophy_set(UI_OBJECT *obj)
{
	set_token_icons_drawable(0);
	set_shield_icons_drawable(0);
	set_cup_icons_drawable(0);
	set_trophy_icons_drawable(0);
	trophy_set_is_tokens = 0;
	if (obj == trophy_button[TROPHY_SET_TOKENS])
	{
		trophy_set_is_tokens = 1;
		set_token_icons_drawable(1);
		set_trophy_background_size(L"TOKEN_ICON_", 1, 15);
	}
	else if (obj == trophy_button[TROPHY_SET_SHIELDS])
	{
		set_shield_icons_drawable(1);
		set_trophy_background_size(L"SHIELD_ICON_", 1, -1);
	}
	else if (obj == trophy_button[TROPHY_SET_CUPS])
	{
		set_cup_icons_drawable(1);
		set_trophy_background_size(L"CUP_ICON_", 1, 9);
	}
	else if (obj == trophy_button[TROPHY_SET_TROPHIES])
	{
		set_trophy_icons_drawable(1);
		set_trophy_background_size(L"TROPHY_ICON_", 1, -1);
	}
	else
	{
#line 868 "\fr3\source\ui\ui_scrns\ui_troph.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("ui_troph.c : Not a valid button");
	}
}

// FUNCTION: 0x4c6740
void set_token_icons_drawable(int drawable)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < NUM_TOKENS; i++)
	{
		UI_OBJECT *icon;

		safe_swprintf(name, 128, L"TOKEN_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, name);
		fn_set_ui_object_drawable[icon->type](icon, drawable);
		if (drawable)
			reset_time_values(icon);
	}
}

// FUNCTION: 0x4c67c0
void set_shield_icons_drawable(int drawable)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < NUM_SHIELDS; i++)
	{
		UI_OBJECT *icon;

		safe_swprintf(name, 128, L"SHIELD_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, name);
		fn_set_ui_object_drawable[icon->type](icon, drawable);
		if (drawable)
			reset_time_values(icon);
	}
}

// FUNCTION: 0x4c6840
void set_cup_icons_drawable(int drawable)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < NUM_CUPS; i++)
	{
		UI_OBJECT *icon;

		safe_swprintf(name, 128, L"CUP_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, name);
		fn_set_ui_object_drawable[icon->type](icon, drawable);
		if (drawable)
			reset_time_values(icon);
	}
}

// FUNCTION: 0x4c68c0
void set_trophy_icons_drawable(int drawable)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < NUM_TROPHIES; i++)
	{
		UI_OBJECT *icon;

		safe_swprintf(name, 128, L"TROPHY_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, name);
		fn_set_ui_object_drawable[icon->type](icon, drawable);
		if (drawable)
			reset_time_values(icon);
	}
}

// FUNCTION: 0x4c6940
void set_trophy_icons_y_start(wchar_t *id, int number)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < number; i++)
	{
		UI_OBJECT *icon;
		float y;

		safe_swprintf(name, 128, L"%s_%d", id, i + 1);
		icon = get_ui_object(trophy_screen, name);
		y = fn_get_ui_object_virtual_y_end[icon->type](icon);
		fn_set_ui_object_virtual_y_start[icon->type](icon, y);
	}
}

/* 1: up, 2: down. */
// FUNCTION: 0x4c69b0
void move_trophy_icons(int direction, wchar_t *id, int number)
{
	wchar_t name[128];
	int i;

	for (i = 0; i < number; i++)
	{
		UI_OBJECT *icon;
		float y;
		float new_y;

		safe_swprintf(name, 128, L"%s_%d", id, i + 1);
		icon = get_ui_object(trophy_screen, name);
		y = fn_get_ui_object_virtual_y_end[icon->type](icon);
		if (direction == 2)
			new_y = y + 0.510416f;
		else
			new_y = y - 0.510416f;
		fn_set_ui_object_virtual_y_end[icon->type](icon, new_y);
		if (direction == 1)
		{
			float start_y = new_y - 1.0f;

			fn_set_ui_object_virtual_y_start[icon->type](icon, start_y);
		}
		reset_time_values(icon);
	}
}

// FUNCTION: 0x4c6a80
void get_trophy_set_icons(wchar_t *id, int *number)
{
	switch (trophy_set)
	{
		case TROPHY_SET_SHIELDS:
			safe_swprintf(id, 128, L"%s", L"SHIELD_ICON");
			*number = NUM_SHIELDS;
			break;
		case TROPHY_SET_TOKENS:
			safe_swprintf(id, 128, L"%s", L"TOKEN_ICON");
			*number = NUM_TOKENS;
			break;
		case TROPHY_SET_CUPS:
			safe_swprintf(id, 128, L"%s", L"CUP_ICON");
			*number = NUM_CUPS;
			break;
		case TROPHY_SET_TROPHIES:
			safe_swprintf(id, 128, L"%s", L"TROPHY_ICON");
			*number = NUM_TROPHIES;
			break;
		default:
#line 1118 "\fr3\source\ui\ui_scrns\ui_troph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_troph.c : Not a valid display mode");
			break;
	}
}

/* The last row can be shorter than the others. */
// FUNCTION: 0x4c6b40
void connect_trophy_icons(UI_OBJECT **icons, int rows, int row_length, int remainder)
{
	int i;
	int row;
	int last;
	int index;
	UI_OBJECT *link;
	int first;
	int from_end;

	for (row = 0; row < rows; row++)
	{
		first = row * row_length;
		last = first + row_length;
		if (row == rows - 1 && remainder)
			last = first + remainder;
		for (i = first; i < last; i++)
		{
			if (i == first)
				link = icons[last - 1];
			else
				link = icons[i - 1];
			fn_set_ui_object_left_connection[icons[i]->type](icons[i], link);
			if (i == last - 1)
				link = icons[first];
			else
				link = icons[i + 1];
			fn_set_ui_object_right_connection[icons[i]->type](icons[i], link);
			if (rows > 1)
			{
				if (row == 0)
				{
					index = (rows - 1) * row_length + i;
					if (remainder)
					{
						if (index > (rows - 1) * row_length + (remainder - 1))
							link = 0;
						else
							link = icons[index];
					}
					else
						link = icons[index];
				}
				else
				{
					index = i - row_length;
					link = icons[index];
				}
				fn_set_ui_object_up_connection[icons[i]->type](icons[i], link);
				if (row == rows - 1)
				{
					from_end = last - i;
					index = row_length - from_end;
					if (remainder)
						index = remainder - from_end;
					link = icons[index];
				}
				else
				{
					index = i + row_length;
					if (row == rows - 2)
					{
						if (remainder && index > (rows - 1) * row_length + (remainder - 1))
							link = 0;
						else
							link = icons[index];
					}
					else
						link = icons[index];
				}
				fn_set_ui_object_down_connection[icons[i]->type](icons[i], link);
			}
		}
	}
}

// FUNCTION: 0x4c6d00
void set_trophy_icon_highlighted(UI_OBJECT *obj, int highlighted)
{
	float x;
	float y;
	float x_size;
	float y_size;
	float x_border;
	float y_border;
	float x_growth;
	float y_growth;

	x = fn_get_ui_object_virtual_x_end[obj->type](obj);
	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x_border = 2.0f / get_screen_width(main_screen);
	y_border = 2.0f / get_screen_height(main_screen);
	x_growth = x_border * 2.0f;
	y_growth = y_border * 2.0f;
	if (highlighted)
	{
		fn_set_ui_object_virtual_x[obj->type](obj, x - x_border);
		fn_set_ui_object_virtual_y[obj->type](obj, y - y_border);
		fn_set_ui_object_virtual_x_size[obj->type](obj, x_size + x_growth);
		fn_set_ui_object_virtual_y_size[obj->type](obj, y_size + y_growth);
	}
	else
	{
		fn_set_ui_object_virtual_x[obj->type](obj, x + x_border);
		fn_set_ui_object_virtual_y[obj->type](obj, y + y_border);
		fn_set_ui_object_virtual_x_size[obj->type](obj, x_size - x_growth);
		fn_set_ui_object_virtual_y_size[obj->type](obj, y_size - y_growth);
	}
}

// FUNCTION: 0x4c6e60
void set_trophy_icon_graphics(void)
{
	int shield_types[NUM_SHIELDS] = { 1, 2, 3, 4, 5, 6, 7 };
	wchar_t id[128];
	char filename[256];
	int trophy_types[NUM_TROPHIES] = { 1, 3, 4 };
	int i;

	for (i = 0; i < NUM_TOKENS; i++)
	{
		UI_OBJECT *icon;
		char *name = tokens[i].filename;
		void *graphic;

		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\TOKENS\\%s.PSD", name);
		safe_swprintf(id, 128, L"TOKEN_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, id);
		graphic = get_texture_graphic_from_filename(filename);
		if (graphic)
			fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
		fn_set_ui_object_item_number[icon->type](icon, (int)name);
	}
	for (i = 0; i < NUM_SHIELDS; i++)
	{
		char *name = get_reward_filename(REWARD_TYPE_SHIELD, shield_types[i]);
		UI_OBJECT *icon;
		void *graphic;

		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\SHIELDS\\%s.PSD", name);
		safe_swprintf(id, 128, L"SHIELD_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, id);
		graphic = get_texture_graphic_from_filename(filename);
		if (graphic)
			fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
		fn_set_ui_object_item_number[icon->type](icon, (int)name);
		shield_names[i] = challenge_theme_info[shield_types[i]].challenge_theme_enum;
	}
	for (i = 0; i < NUM_CUPS; i++)
	{
		char *name = get_reward_filename(REWARD_TYPE_CUP, i + 1);
		UI_OBJECT *icon;
		void *graphic;

		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\CUPS\\%s.PSD", name);
		safe_swprintf(id, 128, L"CUP_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, id);
		graphic = get_texture_graphic_from_filename(filename);
		if (graphic)
			fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
		fn_set_ui_object_item_number[icon->type](icon, (int)name);
		cup_names[i] = ((DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), i + 1) + 1))->text;
	}
	for (i = 0; i < NUM_TROPHIES; i++)
	{
		char *name = get_reward_filename(REWARD_TYPE_TROPHY, trophy_types[i]);
		UI_OBJECT *icon;
		void *graphic;

		safe_sprintf(filename, sizeof(filename), "GRAPHICS\\GAME\\TROPHIES\\%s.PSD", name);
		safe_swprintf(id, 128, L"TROPHY_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, id);
		graphic = get_texture_graphic_from_filename(filename);
		if (graphic)
			fn_set_ui_object_texture_graphic[icon->type](icon, graphic);
		fn_set_ui_object_item_number[icon->type](icon, (int)name);
	}
}

/* What the driver doesn't have yet is dark. */

// FUNCTION: 0x4c7140
void set_trophy_icon_colours(void)
{
	int shield;
	unsigned char g;
	unsigned char a;
	int shield_types[NUM_SHIELDS] = { 1, 2, 3, 4, 5, 6, 7 };
	int profile;
	int trophy;
	int cup;
	int trophy_types[NUM_TROPHIES] = { 1, 3, 4 };
	unsigned char r;
	wchar_t id[128];
	unsigned char b;
	int i;

	r = 150;
	g = 150;
	b = 150;
	a = 0xff;
	profile = get_current_driver_profile_index();
	for (i = 0; i < NUM_TOKENS; i++)
	{
		int unlocked;
		UI_OBJECT *icon;

		safe_swprintf(id, 128, L"TOKEN_ICON_%d", i + 1);
		icon = get_ui_object(trophy_screen, id);
		unlocked = get_profile_reward_unlocked(REWARD_TYPE_TOKEN, profile, tokens[i].car_id);
		if (unlocked)
		{
			fn_set_ui_object_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_highlighted_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
		}
		else
		{
			fn_set_ui_object_colour[icon->type](icon, 150, 150, 150, 0xff);
			fn_set_ui_object_highlighted_colour[icon->type](icon, 150, 150, 150, 0xff);
		}
		fn_set_ui_object_item_number2[icon->type](icon, unlocked);
	}
	for (shield = 0; shield < NUM_SHIELDS; shield++)
	{
		int unlocked;
		UI_OBJECT *icon;

		safe_swprintf(id, 128, L"SHIELD_ICON_%d", shield + 1);
		icon = get_ui_object(trophy_screen, id);
		unlocked = get_profile_reward_unlocked(REWARD_TYPE_SHIELD, profile, shield_types[shield]);
		if (unlocked)
		{
			fn_set_ui_object_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_highlighted_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
		}
		else
		{
			fn_set_ui_object_colour[icon->type](icon, r, g, b, a);
			fn_set_ui_object_highlighted_colour[icon->type](icon, r, g, b, a);
		}
		fn_set_ui_object_item_number2[icon->type](icon, unlocked);
	}
	for (cup = 0; cup < NUM_CUPS; cup++)
	{
		int unlocked;
		UI_OBJECT *icon;

		safe_swprintf(id, 128, L"CUP_ICON_%d", cup + 1);
		icon = get_ui_object(trophy_screen, id);
		unlocked = get_profile_reward_unlocked(REWARD_TYPE_CUP, profile, cup + 1);
		if (unlocked)
		{
			fn_set_ui_object_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_highlighted_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
		}
		else
		{
			fn_set_ui_object_colour[icon->type](icon, r, g, b, a);
			fn_set_ui_object_highlighted_colour[icon->type](icon, r, g, b, a);
		}
		fn_set_ui_object_item_number2[icon->type](icon, unlocked);
	}
	for (trophy = 0; trophy < NUM_TROPHIES; trophy++)
	{
		int unlocked;
		UI_OBJECT *icon;

		safe_swprintf(id, 128, L"TROPHY_ICON_%d", trophy + 1);
		icon = get_ui_object(trophy_screen, id);
		unlocked = get_profile_reward_unlocked(REWARD_TYPE_TROPHY, profile, trophy_types[trophy]);
		if (unlocked)
		{
			fn_set_ui_object_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_highlighted_colour[icon->type](icon, 0xff, 0xff, 0xff, 0xff);
		}
		else
		{
			fn_set_ui_object_colour[icon->type](icon, r, g, b, a);
			fn_set_ui_object_highlighted_colour[icon->type](icon, r, g, b, a);
		}
		fn_set_ui_object_item_number2[icon->type](icon, unlocked);
	}
}

// FUNCTION: 0x4c7550
void start_trophy_set_icons(void)
{
	int number;
	wchar_t id[128];

	get_trophy_set_icons(id, &number);
	set_trophy_icons_y_start(id, number);
}

// FUNCTION: 0x4c7590
void start_trophy_icons_intro(void)
{
	int number;
	float y;
	float title_y;
	wchar_t name[32];
	float x;
	UI_OBJECT *last;
	wchar_t id[128];
	UI_OBJECT *obj;
	UI_OBJECT *first;

	set_trophy_buttons_drawable(0);
	obj = get_ui_object(trophy_screen, L"MENUBAR");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(trophy_screen, L"TITLE");
	x = fn_get_ui_object_virtual_x_end[obj->type](obj) + 0.473438f;
	fn_set_ui_object_virtual_x[obj->type](obj, x);
	title_y = fn_get_ui_object_virtual_y_end[obj->type](obj) + 0.195834f;
	fn_set_ui_object_virtual_y[obj->type](obj, title_y);
	fn_set_ui_object_text_justify[obj->type](obj, 1);
	obj = get_ui_object(trophy_screen, L"TROPHY_BKGND");
	y = fn_get_ui_object_virtual_y_end[obj->type](obj) + 0.510416f;
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	get_trophy_set_icons(id, &number);
	move_trophy_icons(2, id, number);
	first = 0;
	switch (trophy_set)
	{
		case TROPHY_SET_SHIELDS:
			first = get_ui_object(trophy_screen, L"SHIELD_ICON_1");
			safe_swprintf(name, 32, L"SHIELD_ICON_%d", NUM_SHIELDS);
			last = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_TOKENS:
			first = get_ui_object(trophy_screen, L"TOKEN_ICON_1");
			safe_swprintf(name, 32, L"TOKEN_ICON_%d", NUM_TOKENS / 2);
			last = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_CUPS:
			first = get_ui_object(trophy_screen, L"CUP_ICON_1");
			safe_swprintf(name, 32, L"CUP_ICON_%d", NUM_CUPS / 2);
			last = get_ui_object(trophy_screen, name);
			break;
		case TROPHY_SET_TROPHIES:
			first = get_ui_object(trophy_screen, L"TROPHY_ICON_1");
			safe_swprintf(name, 32, L"TROPHY_ICON_%d", NUM_TROPHIES);
			last = get_ui_object(trophy_screen, name);
			break;
		default:
			last = 0;
#line 1830 "\fr3\source\ui\ui_scrns\ui_troph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_troph.c : Not a valid display mode");
			break;
	}
	set_ui_selected_object(first);
	set_ui_object_time_function(last, trophy_icons_intro_finished);
}

// FUNCTION: 0x4c7750
void start_trophy_menu_intro(void)
{
	int number;
	float title_y;
	UI_OBJECT *obj;
	float x;
	wchar_t id[128];
	float y;

	set_trophy_buttons_drawable(1);
	obj = get_ui_object(trophy_screen, L"MENUBAR");
	fn_set_ui_object_drawable[obj->type](obj, 1);
	obj = get_ui_object(trophy_screen, L"TITLE");
	x = fn_get_ui_object_virtual_x_end[obj->type](obj);
	x -= 0.473438f;
	fn_set_ui_object_virtual_x[obj->type](obj, x);
	title_y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	title_y -= 0.195834f;
	fn_set_ui_object_virtual_y[obj->type](obj, title_y);
	fn_set_ui_object_text_justify[obj->type](obj, 2);
	fn_set_ui_object_text_enum[obj->type](obj, 0x24e);
	obj = get_ui_object(trophy_screen, L"TROPHY_BKGND");
	y = fn_get_ui_object_virtual_y_end[obj->type](obj);
	y -= 0.510416f;
	fn_set_ui_object_virtual_y[obj->type](obj, y);
	get_trophy_set_icons(id, &number);
	move_trophy_icons(1, id, number);
	obj = get_ui_object(trophy_screen, L"ICON_HIGHLIGHT");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	if (!trophy_selected_button)
		trophy_selected_button = trophy_button[TROPHY_SET_TOKENS];
	set_ui_selected_object(trophy_selected_button);
}

/* Moves the camera back until the whole model is in view. */

// FUNCTION: 0x4c7890
void trophy_3d_object_loaded_function(UI_3D_OBJECT *object)
{
	float largest;
	float y_distance;
	VECTOR position;
	VIEWPOINT m;
	float distance;
	float x_size;
	float y_size;
	OBJECT_3D_BOUNDS *bounds;
	float x_distance;
	float z_size;
	float pitch;
	float z_distance;
	float heading;
	float roll;

	set_ui_3d_object_light_heading(trophy_3d_object, 130.0f);
	heading = 180.0f;
	pitch = -30.0f;
	roll = 0.0f;
	bounds = func_43e200(func_43d500(object->database_id.number, object->name));
	x_size = bounds->xmax - bounds->xmin;
	y_size = bounds->ymax - bounds->ymin;
	z_size = bounds->zmax - bounds->zmin;
	z_distance = z_size * 2.5f;
	x_distance = x_size * 2.5f;
	y_distance = y_size * 2.75f;
	largest = MAX(x_distance, y_distance);
	distance = MAX(largest, z_distance);
	get_4d_transformation_matrix(&m, RAD(heading), RAD(pitch), RAD(roll), 0.0f, 0.0f, 0.0f);
	position.x = m.zv.x * -distance;
	position.y = m.zv.y * -distance;
	position.z = m.zv.z * -distance;
	position.w = (float)((double)m.zv.w * -distance);
	trophy_3d_object->camera_heading = heading;
	trophy_3d_object->camera_pitch = pitch;
	trophy_3d_object->camera_roll = roll;
	trophy_3d_object->camera_x = position.x;
	trophy_3d_object->camera_y = position.y;
	trophy_3d_object->camera_z = position.z;
	if (!stricmp(trophy_3d_object->name, "CMP_GT"))
		trophy_3d_object->y = 1.5f;
	else
		trophy_3d_object->y = 0.0f;
	if (trophy_set_is_tokens)
	{
		trophy_3d_object->roll = 180.0f;
		trophy_3d_object->y = y_size * 3.0f * m.yv.y;
		trophy_3d_object->z = y_size * 3.0f * m.yv.z;
	}
	set_ui_3d_object_centred(object, 1);
	if (trophy_set_is_tokens)
		object->heading = -130.0f;
	else
		object->heading = -40.0f;
}

/* Slides in from the side, then turns. */

// FUNCTION: 0x4c7a60
void trophy_3d_object_draw_function(UI_3D_OBJECT *object)
{
	if (object->x > 0.0f)
		object->x -= 0.5f;
	else
		object->heading += frame_time * 10.0f;
}

// FUNCTION: 0x4c7a90
void set_trophy_background_size(wchar_t *id, int first, int last)
{
	UI_OBJECT *background;
	wchar_t name[32];
	float end;
	UI_OBJECT *first_icon;
	float bottom;
	UI_OBJECT *last_icon;
	float size;
	float top;
	float y;
	float y_size;
	float border;

	if (last == -1)
		last = first;
	safe_swprintf(name, 32, L"%s%d", id, last);
	last_icon = get_ui_object(trophy_screen, name);
	safe_swprintf(name, 32, L"%s%d", id, first);
	first_icon = get_ui_object(trophy_screen, name);
	end = fn_get_ui_object_virtual_y_end[last_icon->type](last_icon);
	size = fn_get_ui_object_virtual_y_size[last_icon->type](last_icon);
	bottom = end + size;
	top = fn_get_ui_object_virtual_y_end[first_icon->type](first_icon);
	border = 4.0f / get_screen_height(main_screen);
	y = top - border;
	y_size = bottom + border - y;
	background = get_ui_object(trophy_screen, L"TROPHY_BKGND");
	fn_set_ui_object_virtual_y[background->type](background, y);
	fn_set_ui_object_virtual_y_size[background->type](background, y_size);
}

// FUNCTION: 0x4c7b80
void trophy_icons_intro_finished(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *highlight;

	set_ui_object_time_function(obj, 0);
	highlight = get_ui_object(trophy_screen, L"ICON_HIGHLIGHT");
	fn_set_ui_object_drawable[highlight->type](highlight, 1);
	set_ui_3d_object_draw_function(trophy_3d_object, trophy_3d_object_draw_function);
}

/* The tokens are the cars of the challenge themes. */
// FUNCTION: 0x4c7be0
void initialise_trophy_tokens(void)
{
	int count3;
	LINKED_LIST_ELEMENT *element;
	int count7;
	int count2;
	int index;
	int count4;
	int count5;
	int count1;
	int count6;

	element = get_car_database()->first_element;
	count4 = 0;
	count2 = 0;
	count1 = 0;
	count3 = 0;
	count7 = 0;
	count5 = 0;
	count6 = 0;
	index = 0;
	for (; element; element = element->next)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

		if (car->challenge_theme_type)
		{
			int car_id = element->element_id;

			switch (car->challenge_theme_type)
			{
				case 1:
					index = count1 + 3 * NUM_TOKENS_PER_THEME;
					count1++;
					break;
				case 6:
					index = count6++;
					break;
				case 4:
					index = count4 + NUM_TOKENS_PER_THEME;
					count4++;
					break;
				case 2:
					index = count2 + 2 * NUM_TOKENS_PER_THEME;
					count2++;
					break;
				case 3:
					index = count3 + 4 * NUM_TOKENS_PER_THEME;
					count3++;
					break;
				case 7:
					index = count7 + 5 * NUM_TOKENS_PER_THEME;
					count7++;
					break;
				case 5:
					index = count5 + 6 * NUM_TOKENS_PER_THEME;
					count5++;
					break;
				default:
#line 2257 "\fr3\source\ui\ui_scrns\ui_troph.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Not valid theme type");
					break;
			}
			tokens[index].car_id = car_id;
			tokens[index].filename = car->token_filename;
			tokens[index].text = car->token_text_enum;
		}
	}
}

// FUNCTION: 0x4c7cf0
void find_trophy_icons(void)
{
	wchar_t name[64];
	int i;

	for (i = 0; i < NUM_TOKENS; i++)
	{
		safe_swprintf(name, 64, L"TOKEN_ICON_%d", i + 1);
		token_icon[i] = get_ui_object(trophy_screen, name);
	}
	for (i = 0; i < NUM_SHIELDS; i++)
	{
		safe_swprintf(name, 64, L"SHIELD_ICON_%d", i + 1);
		shield_icon[i] = get_ui_object(trophy_screen, name);
	}
	for (i = 0; i < NUM_CUPS; i++)
	{
		safe_swprintf(name, 64, L"CUP_ICON_%d", i + 1);
		cup_icon[i] = get_ui_object(trophy_screen, name);
	}
	for (i = 0; i < NUM_TROPHIES; i++)
	{
		safe_swprintf(name, 64, L"TROPHY_ICON_%d", i + 1);
		trophy_icon[i] = get_ui_object(trophy_screen, name);
	}
}

// FUNCTION: 0x4c7e10
int get_trophy_icon_index(UI_OBJECT *obj)
{
	int i = 0;

	switch (trophy_set)
	{
		case TROPHY_SET_SHIELDS:
			for (i = 0; i < NUM_SHIELDS; i++)
			{
				if (obj == shield_icon[i])
					break;
			}
			break;
		case TROPHY_SET_TOKENS:
			for (i = 0; i < NUM_TOKENS; i++)
			{
				if (obj == token_icon[i])
					break;
			}
			break;
		case TROPHY_SET_CUPS:
			for (i = 0; i < NUM_CUPS; i++)
			{
				if (obj == cup_icon[i])
					break;
			}
			break;
		case TROPHY_SET_TROPHIES:
			for (i = 0; i < NUM_TROPHIES; i++)
			{
				if (obj == trophy_icon[i])
					break;
			}
			break;
		default:
#line 2390 "\fr3\source\ui\ui_scrns\ui_troph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_troph.c : Not a valid display mode");
			break;
	}
	return i;
}

// FUNCTION: 0x4c7ee0
int get_trophy_icon_text(UI_OBJECT *obj)
{
	int index = get_trophy_icon_index(obj);

	switch (trophy_set)
	{
		case TROPHY_SET_SHIELDS:
			return shield_names[index];
		case TROPHY_SET_TOKENS:
			return tokens[index].text;
		case TROPHY_SET_CUPS:
			return cup_names[index];
		case TROPHY_SET_TROPHIES:
			return trophy_names[index];
		default:
#line 2428 "\fr3\source\ui\ui_scrns\ui_troph.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("ui_troph.c : Not a valid display mode");
			break;
	}
	return 0;
}
