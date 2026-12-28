/* \fr3\source\ui\ui_scrns\ui_cmpr.c: the results table screen (UI\CMPR.UI): position, car name and points lists after a race of a
   series, or the overall standings. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_init.h>
#include <ui_funcs.h>

typedef struct
{
	char unknown[0x78];
	int last_car;
} SERIES_DATA;

extern int get_gameflow_current_ui_module_type(void);
extern SERIES_DATA *get_current_competition(void);
extern int get_competition_current_stage(void);
extern int get_competition_position(int car);
extern int get_competition_points_for_position(int position);
extern void update_competition_table(void);
extern void get_competition_table_entry(int *car, int *points, int position);
extern int get_competition_driver_car_text_enum(int car);

#define NUM_CMPR_POSITIONS 6

void cmpr_screen_notify_function(UI_OBJECT *obj, int arg);
void cmpr_menu_bar_select_function(UI_OBJECT *obj, int arg);
void cmpr_set_up_screen(void);
void cmpr_fill_position_list(void);
void cmpr_fill_race_results(void);
void cmpr_fill_standings(void);
void cmpr_set_up_event_screen(void);
void cmpr_clear_lists(void);
void cmpr_set_lists_drawable(int drawable);
void cmpr_background_time_function(UI_OBJECT *obj, int arg);
void cmpr_set_drawable(int drawable);
void cmpr_update(void);

UI_OBJECT *cmpr_screen = 0;

// FUNCTION: 0x4cb390
void initialise_ui_cmpr_screens(void)
{
	UI_OBJECT *menu_bar;

	cmpr_screen = get_screen_ui_object(L"UI\\CMPR.UI");
	initialise_race_screen(cmpr_screen, 0, 1);
	fn_set_ui_object_function[cmpr_screen->type](cmpr_screen, cmpr_screen_notify_function);
	menu_bar = get_ui_object(cmpr_screen, L"MENUBAR");
	fn_set_ui_object_function[menu_bar->type](menu_bar, cmpr_menu_bar_select_function);
	cmpr_fill_position_list();
}

// FUNCTION: 0x4cb3f0
void cmpr_screen_notify_function(UI_OBJECT *obj, int arg)
{
	int drawable = fn_get_ui_object_drawable[obj->type](obj);

	if (drawable == 1)
	{
		initialise_overlay_screen(obj, drawable, 0);
		cmpr_set_up_screen();
		cmpr_set_lists_drawable(0);
		get_ui_object(obj, L"TABLE_BKGND");
		set_ui_selected_object(get_ui_object(cmpr_screen, L"MENUBAR"));
		cmpr_set_drawable(0);
		set_ui_object_time_function(get_ui_object(cmpr_screen, L"SCREEN_BG_PANEL"), cmpr_background_time_function);
		set_back_event_function_ptr(cmpr_update);
	}
	else
	{
		set_ui_object_time_function(obj, 0);
		set_back_event_function_ptr(0);
	}
}

// FUNCTION: 0x4cb480
void cmpr_menu_bar_select_function(UI_OBJECT *obj, int arg)
{
	cmpr_set_lists_drawable(1);
	start_screen_back_animation(cmpr_screen, 1);
}

// FUNCTION: 0x4cb4a0
void cmpr_set_up_screen(void)
{
	UI_OBJECT *title;
	UI_OBJECT *description;
	wchar_t text[64];

	title = get_ui_object(cmpr_screen, L"TITLE");
	description = get_ui_object(cmpr_screen, L"RESULT_DESC");
	switch (get_gameflow_current_ui_module_type())
	{
		case 0x24:
			cmpr_set_up_event_screen();
			break;
		case 0x46:
			fn_set_ui_object_text_enum[title->type](title, 0x226);
			cmpr_fill_standings();
			break;
		case 0x44:
			fn_set_ui_object_text_enum[title->type](title, 0x227);
			safe_swprintf(text, 64, L"%s : %d", get_text(0x51a), get_competition_current_stage() + 1);
			fn_set_ui_object_text[description->type](description, text);
			cmpr_fill_race_results();
			break;
		case 0x45:
			fn_set_ui_object_text_enum[title->type](title, 0x2db);
			cmpr_fill_standings();
			safe_swprintf(text, 64, L"%s : %d", get_text(0x51a), get_competition_current_stage());
			fn_set_ui_object_text[description->type](description, text);
			break;
		default:
#line 228 "\fr3\source\ui\ui_scrns\ui_cmpr.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("cmpr.c : UI MODULE TYPE is not correct for this screen");
			break;
	}
}

// FUNCTION: 0x4cb600
UI_OBJECT *get_ui_cmpr_screen(void)
{
	return cmpr_screen;
}

// FUNCTION: 0x4cb610
void cmpr_fill_position_list(void)
{
	UI_OBJECT *list;
	int i;
	wchar_t text[16];

	list = get_ui_object(cmpr_screen, L"POSITION_LIST");
	for (i = 0; i < NUM_CMPR_POSITIONS; i++)
	{
		safe_swprintf(text, 16, L"%d", i + 1);
		simple_add_to_pop_up_list(text, list);
	}
}

// FUNCTION: 0x4cb660
void cmpr_fill_race_results(void)
{
	UI_OBJECT *points_list;
	int i;
	int player;
	RGB_COLOUR colour;
	wchar_t text[32];
	wchar_t *names[NUM_CMPR_POSITIONS];
	UI_OBJECT *position_list;
	UI_OBJECT *name_list;
	int j;
	int count;

	count = get_current_competition()->last_car;
	for (i = 0; i < NUM_CMPR_POSITIONS; i++)
		names[i] = 0;
	i = 0;
	if (i < count + 1)
	{
		do
		{
			int position = get_competition_position(i);

			names[position - 1] = get_text(get_competition_driver_car_text_enum(i));
			i++;
		} while (i < count + 1);
	}
	position_list = get_ui_object(cmpr_screen, L"POSITION_LIST");
	name_list = get_ui_object(cmpr_screen, L"CAR_NAME_LIST");
	points_list = get_ui_object(cmpr_screen, L"POINTS_LIST");
	cmpr_clear_lists();
	player = get_competition_position(0);
	player--;
	for (j = 0; j < count + 1; j++)
	{
		if (j == player)
		{
			colour.r = 0xff;
			colour.g = 0xff;
			colour.b = 0x99;
			colour.a = 0xff;
		}
		else
		{
			colour.r = 0xcc;
			colour.g = 0xcc;
			colour.b = 0xcc;
			colour.a = 0xff;
		}
		safe_swprintf(text, 32, L"%d", j + 1);
		add_to_pop_up_list(text, position_list, 0, 0, 2, colour);
		add_to_pop_up_list(names[j], name_list, 0, 0, 2, colour);
		safe_swprintf(text, 32, L"%d", get_competition_points_for_position(1 + j));
		add_to_pop_up_list(text, points_list, 0, 0, 2, colour);
	}
}

// FUNCTION: 0x4cb7d0
void cmpr_fill_standings(void)
{
	int i;
	RGB_COLOUR colour;
	UI_OBJECT *points_list;
	UI_OBJECT *name_list;
	int car;
	UI_OBJECT *position_list;
	int points;
	int count;
	wchar_t text[32];
	wchar_t name[128];

	update_competition_table();
	count = get_current_competition()->last_car;
	position_list = get_ui_object(cmpr_screen, L"POSITION_LIST");
	name_list = get_ui_object(cmpr_screen, L"CAR_NAME_LIST");
	points_list = get_ui_object(cmpr_screen, L"POINTS_LIST");
	cmpr_clear_lists();
	for (i = 1; i <= count + 1; i++)
	{
		get_competition_table_entry(&car, &points, i);
		if (car == 0)
		{
			colour.r = 0xff;
			colour.g = 0xff;
			colour.b = 0x99;
			colour.a = 0xff;
		}
		else
		{
			colour.r = 0xcc;
			colour.g = 0xcc;
			colour.b = 0xcc;
			colour.a = 0xff;
		}
		safe_swprintf(name, 128, L"%s", get_text(get_competition_driver_car_text_enum(car)));
		safe_swprintf(text, 32, L"%d", i);
		add_to_pop_up_list(text, position_list, 0, 0, 2, colour);
		add_to_pop_up_list(name, name_list, 0, 0, 2, colour);
		safe_swprintf(text, 32, L"%d", points);
		add_to_pop_up_list(text, points_list, 0, 0, 2, colour);
	}
}

// FUNCTION: 0x4cb920
void cmpr_set_up_event_screen(void)
{
}

// FUNCTION: 0x4cb930
void cmpr_clear_lists(void)
{
	UI_OBJECT *position_list = get_ui_object(cmpr_screen, L"POSITION_LIST");
	UI_OBJECT *name_list = get_ui_object(cmpr_screen, L"CAR_NAME_LIST");
	UI_OBJECT *points_list = get_ui_object(cmpr_screen, L"POINTS_LIST");

	ui_object_destroy_list_items(position_list);
	ui_object_destroy_list_items(name_list);
	ui_object_destroy_list_items(points_list);
}

// FUNCTION: 0x4cb980
void cmpr_set_lists_drawable(int drawable)
{
	UI_OBJECT *obj;

	obj = get_ui_object(cmpr_screen, L"POSITION_LIST");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"CAR_NAME_LIST");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"POINTS_LIST");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
}

// FUNCTION: 0x4cb9e0
void cmpr_background_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	cmpr_set_drawable(1);
}

// FUNCTION: 0x4cba00
void cmpr_set_drawable(int drawable)
{
	UI_OBJECT *obj;

	obj = get_ui_object(cmpr_screen, L"TITLE");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"RESULT_DESC");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"TABLE_HEADER_POSITION_TXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"TABLE_HEADER_CAR_TEXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	obj = get_ui_object(cmpr_screen, L"TABLE_HEADER_POINTS_TXT");
	fn_set_ui_object_drawable[obj->type](obj, drawable);
	cmpr_set_lists_drawable(drawable);
}

// FUNCTION: 0x4cbaa0
void cmpr_update(void)
{
}
