/* \fr3\source\ui\ui_scrns\ui_chall.c: the Ford challenge (UI\CHALL.UI): first a theme is chosen, then one of its cars, with the
   track, the race type and how hard it is. File name from its error messages; names are ours. Original range
   0x4abfa0-0x4ad8ee. */

#include <safestr.h>
#include <debug.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include "../../database/db_car.h"
#include <parser.h>
#include <as_spch.h>
#include <snd_init.h>
#include <translat.h>
#include <frametime.h>
#include <ui_object.h>
#include <ui_attrs.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>
#include <ui_msgbx.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

#define NUM_THEMES 7
#define NUM_THEME_CARS 4
#define REWARD_TYPE_CHALLENGE 2
#define UI_DATA_CHALLENGE_THEME 4
#define UI_DATA_CHALLENGE_CAR 5
#define HALO_BORDER 2.0f
#define MAX_RIBBON_TIME 0.5f

enum CHALLENGE_SCREEN_STATES
{
	CHALLENGE_SCREEN_STATE_THEME = 1,
	CHALLENGE_SCREEN_STATE_THEME_SELECTED,
	CHALLENGE_SCREEN_STATE_CAR,
	CHALLENGE_SCREEN_STATE_CAR_SELECTED
};

enum CHALLENGE_THEME_TYPES
{
	CHALLENGE_THEME_TYPE_INVALID,
	CHALLENGE_THEME_TYPE_CONCEPTS,
	CHALLENGE_THEME_TYPE_GENERATIONS,
	CHALLENGE_THEME_TYPE_GTS,
	CHALLENGE_THEME_TYPE_MUSTANGS,
	CHALLENGE_THEME_TYPE_SVT,
	CHALLENGE_THEME_TYPE_THUNDERBIRDS,
	CHALLENGE_THEME_TYPE_TRUCKS
};

enum INDICATION_TYPES
{
	INDICATION_TYPE_INVALID,
	INDICATION_TYPE_EASY,
	INDICATION_TYPE_MEDIUM,
	INDICATION_TYPE_HARD
};

/* one of the cars of the chosen theme */
typedef struct
{
	UI_OBJECT *icon;
	DATABASE_CAR *car;
	int unlocked;
	int medal;
} CHALLENGE_CAR;

typedef struct
{
	float y_start;
	float y_end;
	float offset_time;
} CHALLENGE_ICON_POSITION;

extern LINKED_LIST *get_car_database(void);
extern int get_reward_unlocked(int type, int index);
extern void *get_car_selected_livery_graphic(DATABASE_CAR *car, int livery);
extern void get_ribbon_graphic_filename(DATABASE_TRACK *track_data, char *filename, RGB_COLOUR *colour);
extern void func_4213b0(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern int func_49c6a0(void);
extern int get_driver_profile_item_used_before(int type);
extern int get_challenge_result(int id);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3990(UI_OBJECT *screen, int a);
extern void func_4a3d80(void (*function)(void));
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

void challenge_notify_function(UI_OBJECT *obj, int arg);
void challenge_highlighted_function(UI_OBJECT *obj, int arg);
void challenge_select_function(UI_OBJECT *obj, int arg);
void challenge_back_function(UI_OBJECT *obj, int arg);
void challenge_select_time_function(void);
void update_challenge_screen(void);
void initialise_challenge_theme_buttons(void);
void initialise_challenge_car_icons(void);
int get_challenge_theme_index(UI_OBJECT *obj);
void set_challenge_theme_cars(int theme);
void set_challenge_car(int index, DATABASE_CAR *car);
void reset_challenge_car_times(void);
void set_challenge_themes_drawable(int drawable);
void set_challenge_texts_drawable(int drawable);
void set_challenge_car_positions(void);
void reset_challenge_screen_time(void);
void set_challenge_bar_positions(void);
int get_challenge_car_index(UI_OBJECT *obj);
void set_challenge_texts(void);
int get_selected_challenge_theme_type(void);
void challenge_car_time_function(UI_OBJECT *obj, int arg);
void set_challenge_car_colours(void);
void set_challenge_theme_links(void);
void select_challenge_car(void);
void create_challenge_indications(UI_OBJECT *parent);
void set_challenge_indication(UI_OBJECT *parent, int type, int on);
void initialise_challenge_ribbon(void);
void challenge_map_draw_function(UI_OBJECT *obj, int arg);
void initialise_challenge_locked_banner(void);
void show_challenge_locked_banner(void);
void hide_challenge_locked_banner(void);
void challenge_locked_time_function(UI_OBJECT *obj, int arg);
void set_challenge_car_name(UI_OBJECT *obj);
void set_challenge_theme_positions(void);

CHALLENGE_ICON_POSITION challenge_icon_positions[4] =
{
	{1.689583f, 0.689583f, 0.033333f}, {0.689583f, 0.689583f, 0.033333f}, {0.689583f, 0.3f, 0.033333f}, {0.3f, 0.3f, 0.033333f}
};
float challenge_title_y[4] = {0.258333f, 0.258333f, 0.166666f, 0.166666f};
float challenge_strip_y[4] = {0.68125f, 0.68125f, 0.289583f, 0.289583f};
int selected_challenge_theme = -1;
int first_challenge_car = -1;
int number_of_challenge_cars = 0;
int challenge_unused = -1;						/* only set */
void *challenge_ribbon_back = 0;
void *challenge_ribbon = 0;
float challenge_ribbon_time = 0.0f;
UI_OBJECT *challenge_locked_banner = 0;
UI_OBJECT *challenge_locked_text = 0;
UI_OBJECT *challenge_screen = 0;
CHALLENGE_CAR challenge_cars[NUM_THEMES];
UI_OBJECT *challenge_button[NUM_THEMES + 1];
int challenge_screen_state;
int selected_challenge_car;
RGB_COLOUR ribbon_colour;

// FUNCTION: 0x4abfa0
void initialise_ui_challenge_screens(void)
{
	UI_OBJECT *obj;

	challenge_screen = get_screen_ui_object(L"UI\\CHALL.UI");
	challenge_screen_state = CHALLENGE_SCREEN_STATE_THEME;
	fn_set_ui_object_function[challenge_screen->type](challenge_screen, challenge_notify_function);
	initialise_challenge_theme_buttons();
	initialise_challenge_car_icons();
	obj = get_ui_object(challenge_screen, L"MAP_AREA");
	fn_set_ui_object_draw_function[obj->type](obj, challenge_map_draw_function);
	initialise_challenge_locked_banner();
	set_challenge_theme_positions();
}

// FUNCTION: 0x4ac000
UI_OBJECT *get_ui_challenge_screen(void)
{
	return challenge_screen;
}

// FUNCTION: 0x4ac010
void challenge_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	if (challenge_screen_state == CHALLENGE_SCREEN_STATE_CAR_SELECTED && func_49c6a0() == 1)
		challenge_screen_state = CHALLENGE_SCREEN_STATE_CAR;
	else
	{
		*(volatile int *)&challenge_screen_state = CHALLENGE_SCREEN_STATE_THEME;	/* the original stores it at once */
		set_ui_selected_object(challenge_button[1]);
	}
	func_4a2980(obj, 0x1aa, 1, 1);
	update_challenge_screen();
	if (func_49c6a0() == 1)
		return;
	if (get_driver_profile_item_used_before(1))
		return;
	a_message_box_with_function(get_text(0x1c2), (UI_OBJECT_NOTIFY_FUNCTION)stop_application_speech);
	play_application_direct_speech(SPEECH_EVENT_TYPE_UI_MAIN_CHALLENGE_INTRO);
}

// FUNCTION: 0x4ac0b0
void challenge_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (!arg)
	{
		if (challenge_screen_state == CHALLENGE_SCREEN_STATE_THEME)
		{
			func_4a3da0(challenge_screen, obj, 0, 0, 0);
			set_challenge_theme_cars(get_challenge_theme_index(obj));
			set_challenge_car_colours();
			reset_challenge_car_times();
		}
		else
		{
			UI_OBJECT *halo;
			float x;
			float y;
			float x_border;
			float y_border;
			float halo_x;
			float halo_y;

			halo = get_ui_object(challenge_screen, L"ICON_SELECTION_HIGHLIGHT");
			if (challenge_cars[get_challenge_car_index(obj)].unlocked)
			{
				fn_set_ui_object_colour[halo->type](halo, 0xff, 0xff, 0x33, 0xff);
				hide_challenge_locked_banner();
			}
			else
			{
				fn_set_ui_object_colour[halo->type](halo, 0xff, 0, 0, 0xff);
				show_challenge_locked_banner();
			}
			x = fn_get_ui_object_virtual_x_end[obj->type](obj);
			y = fn_get_ui_object_virtual_y_end[obj->type](obj);
			x_border = HALO_BORDER / get_screen_width(main_screen);
			y_border = HALO_BORDER / get_screen_height(main_screen);
			halo_x = x - x_border;
			halo_y = y - y_border;
			fn_set_ui_object_virtual_x[halo->type](halo, halo_x);
			fn_set_ui_object_virtual_y[halo->type](halo, halo_y);
			set_challenge_texts();
			initialise_challenge_ribbon();
			set_challenge_car_name(obj);
		}
	}
}

// FUNCTION: 0x4ac230
void challenge_select_function(UI_OBJECT *obj, int arg)
{
	LINKED_LIST *car_database;
	LINKED_LIST_ELEMENT *element;

	reset_ui_object(obj);
	switch (challenge_screen_state)
	{
		case CHALLENGE_SCREEN_STATE_THEME:
			selected_challenge_theme = get_challenge_theme_index(get_ui_selected_object());
			challenge_screen_state = CHALLENGE_SCREEN_STATE_THEME_SELECTED;
			update_challenge_screen();
			play_application_speech_theme(get_selected_challenge_theme_type());
			func_4a3d80(challenge_select_time_function);
			func_4a36b0(challenge_screen);
			break;
		case CHALLENGE_SCREEN_STATE_CAR:
			if (challenge_cars[get_challenge_car_index(obj)].unlocked)
			{
				car_database = get_car_database();
				selected_challenge_car = get_challenge_car_index(get_ui_selected_object());
				element = get_linked_list_element_from_id(car_database, challenge_cars[selected_challenge_car].car->car_id);
				add_ui_data_item_int(get_ui_data_output_ptr(), UI_DATA_CHALLENGE_THEME, get_selected_challenge_theme_type());
				add_ui_data_item_int(get_ui_data_output_ptr(), UI_DATA_CHALLENGE_CAR, (int)element);
				challenge_screen_state = CHALLENGE_SCREEN_STATE_CAR_SELECTED;
				update_challenge_screen();
				set_ui_selected_object(get_ui_object(challenge_screen, L"ICON_SELECTION_HIGHLIGHT"));
				func_4a3d80(challenge_select_time_function);
				func_4a36b0(challenge_screen);
				play_application_direct_speech(SPEECH_EVENT_TYPE_UI_CHALL_CHALLENGE_SELECTED);
			}
			break;
		case CHALLENGE_SCREEN_STATE_THEME_SELECTED:
		case CHALLENGE_SCREEN_STATE_CAR_SELECTED:
#line 568 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("SELECT FUNCTION SHOULD NOT BE CALLED WHEN SCREEN IS IN THIS STATE");
			break;
		default:
#line 573 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("INVALID SCREEN STATE");
	}
}

// FUNCTION: 0x4ac380
void challenge_back_function(UI_OBJECT *obj, int arg)
{
	set_back_event_function_ptr(0);
	first_challenge_car = -1;
	challenge_screen_state = CHALLENGE_SCREEN_STATE_THEME;
	update_challenge_screen();
}

// FUNCTION: 0x4ac3b0
void challenge_select_time_function(void)
{
	UI_OBJECT *obj;

	switch (challenge_screen_state)
	{
		case CHALLENGE_SCREEN_STATE_THEME_SELECTED:
			challenge_screen_state = CHALLENGE_SCREEN_STATE_CAR;
			obj = get_ui_selected_object();
			fn_set_ui_object_highlighted_font_colour_end[obj->type](obj, ui_black_colour.r, ui_black_colour.g, ui_black_colour.b, 0xff);
			fn_set_ui_object_highlighted_colour_end[obj->type](obj, ui_highlighted_text_colour_cycle_to.r,
				ui_highlighted_text_colour_cycle_to.g, ui_highlighted_text_colour_cycle_to.b, 0xff);
			break;
		case CHALLENGE_SCREEN_STATE_CAR_SELECTED:
			set_game_flow_ui_module_state(2);
			return;
		default:
#line 646 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("NOT A VALID SCREEN STATE");
	}
	func_4a3990(challenge_screen, 1);
	update_challenge_screen();
	reset_challenge_screen_time();
}

// FUNCTION: 0x4ac490
void update_challenge_screen(void)
{
	UI_OBJECT *title;
	UI_OBJECT *map;
	UI_OBJECT *race_type;
	UI_OBJECT *obj;
	float x;
	float y;

	title = get_ui_object(challenge_screen, L"TITLE");
	map = get_ui_object(challenge_screen, L"MAP_AREA");
	race_type = get_ui_object(challenge_screen, L"RACE_TYPE_GRAPHIC");
	switch (challenge_screen_state)
	{
		case CHALLENGE_SCREEN_STATE_THEME:
			fn_set_ui_object_texture_graphic_enum[challenge_screen->type](challenge_screen,
				get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADB.PSD"));
			set_challenge_theme_links();
			set_challenge_themes_drawable(1);
			set_challenge_texts_drawable(0);
			first_challenge_car = -1;
			fn_set_ui_object_text_enum[title->type](title, 0xc7);
			if (selected_challenge_theme == -1)
				set_ui_selected_object(challenge_button[1]);
			else
				set_ui_selected_object(challenge_button[selected_challenge_theme]);
			obj = get_ui_object(challenge_screen, L"MENUBAR");
			x = fn_get_ui_object_virtual_x_end[obj->type](obj);
			y = fn_get_ui_object_virtual_y_end[obj->type](obj);
			fn_set_ui_object_virtual_x_start[obj->type](obj, x);
			fn_set_ui_object_virtual_y_start[obj->type](obj, y);
			fn_set_ui_object_drawable[map->type](map, 0);
			fn_set_ui_object_drawable[race_type->type](race_type, 0);
			hide_challenge_locked_banner();
			break;
		case CHALLENGE_SCREEN_STATE_CAR:
			fn_set_ui_object_texture_graphic_enum[challenge_screen->type](challenge_screen,
				get_texture_graphic_enum_from_filename("GRAPHICS\\GAME\\COMMON\\GRADY.PSD"));
			if (first_challenge_car == -1)
				first_challenge_car = 0;
			set_challenge_themes_drawable(0);
			set_challenge_texts_drawable(1);
			obj = get_ui_object(challenge_screen, L"ICON_SELECTION_HIGHLIGHT");
			fn_set_ui_object_drawable[obj->type](obj, 0);
			fn_set_ui_object_text_enum[title->type](title, 0xc6);
			obj = get_ui_object(challenge_screen, L"THEME_TITLE_TEXT");
			func_4a3da0(challenge_screen, obj, 0, 0, 0);
			challenge_unused = -1;
			obj = get_ui_object(challenge_screen, L"MENUBAR");
			x = fn_get_ui_object_virtual_x_end[obj->type](obj);
			y = fn_get_ui_object_virtual_y_end[obj->type](obj);
			fn_set_ui_object_virtual_x_start[obj->type](obj, x);
			fn_set_ui_object_virtual_y_start[obj->type](obj, y);
			set_back_event_function_ptr(challenge_back_function);
			break;
		case CHALLENGE_SCREEN_STATE_THEME_SELECTED:
		case CHALLENGE_SCREEN_STATE_CAR_SELECTED:
			break;
		default:
#line 823 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("NOT A VALID SCREEN STATE");
	}
	set_challenge_car_positions();
	if (challenge_screen_state == CHALLENGE_SCREEN_STATE_CAR)
		select_challenge_car();
	set_challenge_bar_positions();
}

// FUNCTION: 0x4ac720
void initialise_challenge_theme_buttons(void)
{
	wchar_t *theme_names[NUM_THEMES] = {L"THUNDERBIRDS", L"MUSTANGS", L"GENERATIONS", L"CONCEPTS", L"GT", L"TRUCKS", L"SVT"};
	wchar_t name[32];
	int i;

	for (i = 1; i < NUM_THEMES + 1; i++)
	{
		safe_swprintf(name, 32, L"%s_BUTTON", theme_names[i - 1]);
		challenge_button[i] = get_ui_object(challenge_screen, name);
		fn_set_ui_object_highlighted_function[challenge_button[i]->type](challenge_button[i], challenge_highlighted_function);
		fn_set_ui_object_function[challenge_button[i]->type](challenge_button[i], challenge_select_function);
	}
}

// FUNCTION: 0x4ac7a0
void initialise_challenge_car_icons(void)
{
	wchar_t name[32];
	int i;

	for (i = 0; i < NUM_THEME_CARS; i++)
	{
		safe_swprintf(name, 32, L"CAR_ICON_%d", i + 1);
		challenge_cars[i].icon = get_ui_object(challenge_screen, name);
		fn_set_ui_object_highlighted_function[challenge_cars[i].icon->type](challenge_cars[i].icon, challenge_highlighted_function);
		fn_set_ui_object_function[challenge_cars[i].icon->type](challenge_cars[i].icon, challenge_select_function);
		create_challenge_indications(challenge_cars[i].icon);
		challenge_cars[i].car = 0;
	}
}

// FUNCTION: 0x4ac820
int get_challenge_theme_index(UI_OBJECT *obj)
{
	int index = 0;
	int i;

	for (i = 1; i < NUM_THEMES + 1; i++)
	{
		if (obj == challenge_button[i])
		{
			index = i;
			break;
		}
	}
	return index;
}

// FUNCTION: 0x4ac860
void set_challenge_theme_cars(int theme)
{
	int theme_types[NUM_THEMES] =
	{
		CHALLENGE_THEME_TYPE_THUNDERBIRDS, CHALLENGE_THEME_TYPE_MUSTANGS, CHALLENGE_THEME_TYPE_GENERATIONS, CHALLENGE_THEME_TYPE_CONCEPTS,
		CHALLENGE_THEME_TYPE_GTS, CHALLENGE_THEME_TYPE_TRUCKS, CHALLENGE_THEME_TYPE_SVT
	};
	LINKED_LIST *car_database = get_car_database();
	LINKED_LIST_ELEMENT *element;
	int count;
	int i;

	for (i = 0; i < NUM_THEME_CARS; i++)
	{
		fn_set_ui_object_texture_graphic[challenge_cars[i].icon->type](challenge_cars[i].icon, 0);
		challenge_cars[i].car = 0;
		challenge_cars[i].unlocked = 0;
	}
	count = 0;
	first_challenge_car = -1;
	number_of_challenge_cars = 0;
	for (element = car_database->first_element; element; element = element->next)
	{
		DATABASE_CAR *car = (DATABASE_CAR *)(element + 1);

		if (car->challenge_theme_type == theme_types[theme - 1])
		{
			set_challenge_car(count, car);
			if (challenge_cars[count].unlocked && first_challenge_car == -1)
				first_challenge_car = count;
			count++;
		}
	}
	number_of_challenge_cars = count;
}

// FUNCTION: 0x4ac920
void set_challenge_car(int index, DATABASE_CAR *car)
{
	void *graphic;

	graphic = get_car_selected_livery_graphic(car, 1);
	fn_set_ui_object_texture_graphic[challenge_cars[index].icon->type](challenge_cars[index].icon, graphic);
	challenge_cars[index].car = car;
	challenge_cars[index].unlocked = get_reward_unlocked(REWARD_TYPE_CHALLENGE, car->car_id);
	challenge_cars[index].medal = get_challenge_result(car->car_id);
}

// FUNCTION: 0x4ac980
void reset_challenge_car_times(void)
{
	int i;

	for (i = 0; i < NUM_THEME_CARS; i++)
		reset_time_values(challenge_cars[i].icon);
}

// FUNCTION: 0x4ac9a0
void set_challenge_themes_drawable(int drawable)
{
	UI_OBJECT *obj;
	int i;

	obj = get_ui_object(challenge_screen, L"LOGO_BKGND");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(challenge_screen, L"FORD_RACING_LOGO");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	for (i = 1; i < NUM_THEMES + 1; i++)
		fn_set_ui_object_drawable[challenge_button[i]->type](challenge_button[i], drawable);
}

// FUNCTION: 0x4aca00
void set_challenge_texts_drawable(int drawable)
{
	UI_OBJECT *obj;

	obj = get_ui_object(challenge_screen, L"THEME_TITLE_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(challenge_screen, L"TRACK_DESC");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(challenge_screen, L"CHALLENGE_DESC");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(challenge_screen, L"ICON_SELECTION_HIGHLIGHT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4aca90
void set_challenge_car_positions(void)
{
	float offset_time = 0.0f;
	int i;
	int direction = 1;
	int keep_x = 0;
	int fade = 0;
	int same_time = 0;

	switch (challenge_screen_state)
	{
		case CHALLENGE_SCREEN_STATE_THEME:
			offset_time = challenge_icon_positions[challenge_screen_state - 1].offset_time;
			direction = 1;
			keep_x = 0;
			fade = 0;
			same_time = 0;
			break;
		case CHALLENGE_SCREEN_STATE_CAR:
			offset_time = challenge_icon_positions[challenge_screen_state - 1].offset_time * NUM_THEME_CARS;
			direction = -1;
			keep_x = 0;
			fade = 0;
			same_time = 0;
			break;
		case CHALLENGE_SCREEN_STATE_THEME_SELECTED:
			offset_time = challenge_icon_positions[challenge_screen_state - 1].offset_time;
			direction = 1;
			keep_x = 1;
			fade = 0;
			same_time = 0;
			break;
		case CHALLENGE_SCREEN_STATE_CAR_SELECTED:
			offset_time = challenge_icon_positions[challenge_screen_state - 1].offset_time;
			direction = 1;
			keep_x = 1;
			fade = 1;
			same_time = 1;
			break;
		default:
#line 1186 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("NOT VALID SCREEN STATE");
	}
	for (i = 0; i < NUM_THEME_CARS; i++)
	{
		fn_set_ui_object_y_start[challenge_cars[i].icon->type](challenge_cars[i].icon,
			challenge_icon_positions[challenge_screen_state - 1].y_start);
		fn_set_ui_object_y_end[challenge_cars[i].icon->type](challenge_cars[i].icon,
			challenge_icon_positions[challenge_screen_state - 1].y_end);
		if (keep_x == 1)
		{
			float x = fn_get_ui_object_x_end[challenge_cars[i].icon->type](challenge_cars[i].icon);

			fn_set_ui_object_x_start[challenge_cars[i].icon->type](challenge_cars[i].icon, x);
		}
		set_ui_object_offset_time(challenge_cars[i].icon, offset_time);
		offset_time += direction * challenge_icon_positions[challenge_screen_state - 1].offset_time;
		if (fade == 1)
		{
			if (get_ui_selected_object() != challenge_cars[i].icon)
				fn_set_ui_object_colour_start[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0);
			else
				fn_set_ui_object_colour_start[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
		}
		if (same_time == 1)
			set_ui_object_offset_time(challenge_cars[i].icon, offset_time);
		if (i == 0)
		{
			if (challenge_screen_state == CHALLENGE_SCREEN_STATE_CAR)
				set_ui_object_time_function(challenge_cars[i].icon, challenge_car_time_function);
			else
				set_ui_object_time_function(challenge_cars[i].icon, 0);
		}
	}
}

// FUNCTION: 0x4accb0
void reset_challenge_screen_time(void)
{
	reset_time_values(challenge_screen);
}

// FUNCTION: 0x4accc0
void set_challenge_bar_positions(void)
{
	UI_OBJECT *obj;

	obj = get_ui_object(challenge_screen, L"TITLE");
	fn_set_ui_object_y[obj->type](obj, challenge_title_y[challenge_screen_state - 1]);
	obj = get_ui_object(challenge_screen, L"CAR_BKGND_STRIP");
	fn_set_ui_object_y[obj->type](obj, challenge_strip_y[challenge_screen_state - 1]);
	if (challenge_screen_state == CHALLENGE_SCREEN_STATE_CAR_SELECTED)
		fn_set_ui_object_colour_start[obj->type](obj, 0x5f, 0x5f, 0x5a, 0);
	else
		fn_set_ui_object_colour_start[obj->type](obj, 0x5f, 0x5f, 0x5a, 0xff);
}

// FUNCTION: 0x4acd50
int get_challenge_car_index(UI_OBJECT *obj)
{
	int i;

	for (i = 0; i < number_of_challenge_cars; i++)
		if (obj == challenge_cars[i].icon)
			return i;
	return -1;
}

// FUNCTION: 0x4acd90
void set_challenge_texts(void)
{
	wchar_t text[256];
	char filename[256];
	CHALLENGE_INFO *info;
	DATABASE_GAMEPLAY *gameplay_data;
	UI_OBJECT *track;
	UI_OBJECT *challenge;
	UI_OBJECT *race_type;
	void *graphic;

	info = get_challenge_info_array_ptr(challenge_cars[get_challenge_car_index(get_ui_selected_object())].car->car_id);
	track = get_ui_object(challenge_screen, L"TRACK_DESC");
	challenge = get_ui_object(challenge_screen, L"CHALLENGE_DESC");
	safe_swprintf(text, 256, L"%s : %s", get_text(0x1d5), get_text(info->track_data->text_enum));
	fn_set_ui_object_text[track->type](track, text);
	gameplay_data = info->gameplay_data;
	safe_swprintf(text, 256, L"%s : %s", get_text(0xc6), get_text(gameplay_data->ingame_text));
	fn_set_ui_object_text[challenge->type](challenge, text);
	race_type = get_ui_object(challenge_screen, L"RACE_TYPE_GRAPHIC");
	safe_sprintf(filename, 256, "GRAPHICS\\GAME\\COMMON\\MODEICON\\%s.PSD", gameplay_data->icon_filename);
	graphic = get_texture_graphic_from_filename(filename);
	fn_set_ui_object_texture_graphic[race_type->type](race_type, graphic);
}

// FUNCTION: 0x4aced0
int get_selected_challenge_theme_type(void)
{
	switch (selected_challenge_theme)
	{
		case 1:
			return CHALLENGE_THEME_TYPE_THUNDERBIRDS;
		case 2:
			return CHALLENGE_THEME_TYPE_MUSTANGS;
		case 3:
			return CHALLENGE_THEME_TYPE_GENERATIONS;
		case 4:
			return CHALLENGE_THEME_TYPE_CONCEPTS;
		case 5:
			return CHALLENGE_THEME_TYPE_GTS;
		case 6:
			return CHALLENGE_THEME_TYPE_TRUCKS;
		case 7:
			return CHALLENGE_THEME_TYPE_SVT;
		default:
#line 1444 "\fr3\source\ui\ui_scrns\ui_chall.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("CHALLENGE SELECT : Not a valid selected_theme_index");
			return -1;
	}
}

// FUNCTION: 0x4acf50
void challenge_car_time_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *halo;
	UI_OBJECT *map;
	UI_OBJECT *race_type;

	set_ui_object_time_function(obj, 0);
	halo = get_ui_object(challenge_screen, L"ICON_SELECTION_HIGHLIGHT");
	fn_set_ui_object_drawable[halo->type](halo, 1);
	map = get_ui_object(challenge_screen, L"MAP_AREA");
	race_type = get_ui_object(challenge_screen, L"RACE_TYPE_GRAPHIC");
	fn_set_ui_object_drawable[map->type](map, 1);
	fn_set_ui_object_drawable[race_type->type](race_type, 1);
}

// FUNCTION: 0x4acfc0
void set_challenge_car_colours(void)
{
	int i;

	for (i = 0; i < NUM_THEME_CARS; i++)
	{
		set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_EASY, 0);
		set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_MEDIUM, 0);
		set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_HARD, 0);
		if (challenge_cars[i].unlocked)
		{
			fn_set_ui_object_colour_start[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_colour_end[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_highlighted_colour[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
			switch (challenge_cars[i].medal)
			{
				case 1:
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_EASY, 1);
					break;
				case 2:
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_EASY, 1);
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_MEDIUM, 1);
					break;
				case 3:
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_EASY, 1);
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_MEDIUM, 1);
					set_challenge_indication(challenge_cars[i].icon, INDICATION_TYPE_HARD, 1);
					break;
				default:
					fn_set_ui_object_colour_start[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
					fn_set_ui_object_colour_end[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
					fn_set_ui_object_highlighted_colour[challenge_cars[i].icon->type](challenge_cars[i].icon, 0xff, 0xff, 0xff, 0xff);
			}
		}
		else
		{
			fn_set_ui_object_colour_start[challenge_cars[i].icon->type](challenge_cars[i].icon, 0x9b, 0x9b, 0x9b, 0xff);
			fn_set_ui_object_colour_end[challenge_cars[i].icon->type](challenge_cars[i].icon, 0x9b, 0x9b, 0x9b, 0xff);
			fn_set_ui_object_highlighted_colour[challenge_cars[i].icon->type](challenge_cars[i].icon, 0x9b, 0x9b, 0x9b, 0xff);
		}
	}
}

// FUNCTION: 0x4ad1e0
void set_challenge_theme_links(void)
{
	int available[NUM_THEMES + 1];
	int i;
	int j;

	for (i = 1; i < NUM_THEMES + 1; i++)
	{
		set_challenge_theme_cars(i);
		available[i] = 0;
		for (j = 0; j < number_of_challenge_cars; j++)
			if (challenge_cars[j].unlocked == 1)
				available[i] = 1;
		available[i] = 1;						/* every theme can be opened after all */
		if (available[i] == 1)
		{
			fn_set_ui_object_colour_start[challenge_button[i]->type](challenge_button[i], ui_text_colour.r, ui_text_colour.g,
				ui_text_colour.b, 0xff);
			fn_set_ui_object_colour_end[challenge_button[i]->type](challenge_button[i], ui_text_colour.r, ui_text_colour.g,
				ui_text_colour.b, 0xff);
		}
		else
		{
			fn_set_ui_object_colour_start[challenge_button[i]->type](challenge_button[i], ui_disabled_colour.r,
				ui_disabled_colour.g, ui_disabled_colour.b, 0x7f);
			fn_set_ui_object_colour_end[challenge_button[i]->type](challenge_button[i], ui_disabled_colour.r,
				ui_disabled_colour.g, ui_disabled_colour.b, 0x7f);
		}
	}
	for (i = 1; i < NUM_THEMES + 1; i++)
	{
		if (available[i] == 1)
		{
			UI_OBJECT *obj = challenge_button[i];
			UI_OBJECT *link;

			j = i + 1;
			if (j == NUM_THEMES + 1)
				j = 1;
			link = 0;
			while (obj != challenge_button[j])
			{
				if (available[j] == 1)
				{
					link = challenge_button[j];
					break;
				}
				j++;
				if (j == NUM_THEMES + 1)
					j = 1;
			}
			fn_set_ui_object_down_connection[obj->type](obj, link);
			j = i - 1;
			link = 0;
			if (j == 0)
				j = NUM_THEMES;
			while (obj != challenge_button[j])
			{
				if (available[j] == 1)
				{
					link = challenge_button[j];
					break;
				}
				j--;
				if (j == 0)
					j = NUM_THEMES;
			}
			fn_set_ui_object_up_connection[obj->type](obj, link);
		}
	}
}

// FUNCTION: 0x4ad400
void select_challenge_car(void)
{
	set_ui_selected_object(challenge_cars[first_challenge_car].icon);
}

// FUNCTION: 0x4ad420
void create_challenge_indications(UI_OBJECT *parent)
{
	wchar_t *names[3] = {L"INDICATION_HARD", L"INDICATION_MEDIUM", L"INDICATION_EASY"};
	float x = 1.0f;
	int i;

	for (i = 0; i < 3; i++)
	{
		UI_OBJECT *obj;
		float new_x;

		obj = create_ui_object(UI_TYPE_GRAPHIC,
			ui_attr_object_id, names[i],
			ui_attr_parent, parent,
			ui_attr_autosize, 0,
			ui_attr_size, 0.167, 0.205882,
			ui_attr_colour, 0x34, 0x34, 0x34, 0xff,
			ui_attr_end);
		new_x = x - fn_get_ui_object_virtual_x_size[obj->type](obj);
		fn_set_ui_object_virtual_x[obj->type](obj, new_x);
		fn_set_ui_object_virtual_y[obj->type](obj, 0.764705f);
		fn_set_ui_object_texture_graphic[obj->type](obj, get_texture_graphic_from_filename("GRAPHICS\\GAME\\DOT.PSD"));
		x = new_x;
	}
}

// FUNCTION: 0x4ad4f0
void set_challenge_indication(UI_OBJECT *parent, int type, int on)
{
	RGB_COLOUR colours[3];
	wchar_t *names[4] = {L"INVALID", L"INDICATION_EASY", L"INDICATION_MEDIUM", L"INDICATION_HARD"};
	UI_OBJECT *obj;

	colours[0].r = 0x5e;
	colours[0].g = 0xcc;
	colours[0].b = 0x4a;
	colours[0].a = 0xff;
	colours[1].r = 0xff;
	colours[1].g = 0xff;
	colours[1].b = 0x66;
	colours[1].a = 0xff;
	colours[2].r = 0xcc;
	colours[2].g = 0x33;
	colours[2].b = 0;
	colours[2].a = 0xff;
	obj = get_ui_object(parent, names[type]);
	if (on)
		fn_set_ui_object_colour[obj->type](obj, colours[type - 1].r, colours[type - 1].g, colours[type - 1].b, colours[type - 1].a);
	else
		fn_set_ui_object_colour[obj->type](obj, 0x34, 0x34, 0x34, 0xff);
}

// FUNCTION: 0x4ad5a0
void initialise_challenge_ribbon(void)
{
	char filename[256];
	DATABASE_CAR *car;

	challenge_ribbon_back = get_texture_graphic_from_filename("GRAPHICS\\GAME\\RIBBONS\\RIBBAK.PSD");
	car = challenge_cars[get_challenge_car_index(get_ui_selected_object())].car;
	get_challenge_info_array_ptr(car->car_id);
	get_ribbon_graphic_filename(get_challenge_info_array_ptr(car->car_id)->track_data, filename, &ribbon_colour);
	challenge_ribbon = get_texture_graphic_from_filename(filename);
	challenge_ribbon_time = 0.0f;
}

// FUNCTION: 0x4ad620
void challenge_map_draw_function(UI_OBJECT *obj, int arg)
{
	float x_size;
	float y_size;
	float x;
	float y;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	get_screen_width(main_screen);
	get_screen_height(main_screen);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x = fn_get_ui_object_virtual_x[obj->type](obj);
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	x_size = fn_get_ui_object_virtual_x_size[obj->type](obj);
	y_size = fn_get_ui_object_virtual_y_size[obj->type](obj);
	x = fn_get_ui_object_virtual_x[obj->type](obj);
	y = fn_get_ui_object_virtual_y[obj->type](obj);
	func_4213b0(x, y, x + x_size, y + y_size, challenge_ribbon, ribbon_colour);
	challenge_ribbon_time += frame_time;
	challenge_ribbon_time = CLAMP(challenge_ribbon_time, 0.0f, MAX_RIBBON_TIME);
}

// FUNCTION: 0x4ad770
void initialise_challenge_locked_banner(void)
{
	challenge_locked_banner = get_ui_object(challenge_screen, L"LOCKED_BANNER");
	challenge_locked_text = get_ui_object(challenge_locked_banner, L"LOCKED_TEXT");
	fn_set_ui_object_drawable[challenge_locked_banner->type](challenge_locked_banner, 0);
}

// FUNCTION: 0x4ad7b0
void show_challenge_locked_banner(void)
{
	reset_time_values(challenge_locked_banner);
	fn_set_ui_object_drawable[challenge_locked_text->type](challenge_locked_text, 0);
	set_ui_object_time_function(challenge_locked_banner, challenge_locked_time_function);
	fn_set_ui_object_drawable[challenge_locked_banner->type](challenge_locked_banner, 1);
}

// FUNCTION: 0x4ad800
void hide_challenge_locked_banner(void)
{
	fn_set_ui_object_drawable[challenge_locked_banner->type](challenge_locked_banner, 0);
}

// FUNCTION: 0x4ad820
void challenge_locked_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_drawable[challenge_locked_text->type](challenge_locked_text, 1);
}

// FUNCTION: 0x4ad840
void set_challenge_car_name(UI_OBJECT *obj)
{
	DATABASE_CAR *car = challenge_cars[get_challenge_car_index(obj)].car;

	obj = get_ui_object(challenge_screen, L"THEME_TITLE_TEXT");
	fn_set_ui_object_text_enum[obj->type](obj, car->text_enum);
}

// FUNCTION: 0x4ad870
void set_challenge_theme_positions(void)
{
	float y1;
	float y2;
	float spacing;
	float y;
	int i;

	y1 = fn_get_ui_object_virtual_y[challenge_button[1]->type](challenge_button[1]);
	y2 = fn_get_ui_object_virtual_y[challenge_button[2]->type](challenge_button[2]);
	spacing = y2 - y1;
	y = y2;
	for (i = 3; i < NUM_THEMES + 1; i++)
	{
		float new_y = y + spacing;

		fn_set_ui_object_virtual_y[challenge_button[i]->type](challenge_button[i], new_y);
		y = new_y;
	}
}

// FUNCTION: 0x4ad8e0
DATABASE_CAR *get_selected_challenge_car(void)
{
	return challenge_cars[selected_challenge_car].car;
}
