/* \fr3\source\ui\ui_scrns\ui_endc.c: the competition end screen (UI\ENDC.UI): the competition's graphic and title, the final
   position, and the player's end-of-competition speech. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <safestr.h>
#include <rgb.h>
#include <linklist.h>
#include <gamepool.h>
#include <entity.h>
#include <ent_data.h>
#include <as_spch.h>
#include <db_comp.h>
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

extern int get_gameflow_current_competition_id(void);
extern SERIES_DATA *get_current_competition(void);
extern int get_competition_table_position(int car);

void endc_screen_notify_function(UI_OBJECT *obj, int arg);
void endc_bar_select_function(UI_OBJECT *obj, int arg);
void endc_screen_time_function(UI_OBJECT *obj, int arg);
void endc_start_graphics(UI_OBJECT *obj);
void endc_graphic_area_1_time_function(UI_OBJECT *obj, int arg);
void endc_graphic_area_2_time_function(UI_OBJECT *obj, int arg);
void endc_show_bar(UI_OBJECT *obj, int show);
void endc_set_position_colour(UI_OBJECT *obj, int highlight);
void endc_set_up_graphics(UI_OBJECT *obj);
void endc_graphic_draw_function(UI_OBJECT *obj, int arg);
void endc_set_title(UI_OBJECT *obj);
void endc_set_position(UI_OBJECT *obj);
void endc_update(void);

void *endc_graphics = 0;
UI_OBJECT *endc_screen;
int endc_bottom_bar_shown;

// FUNCTION: 0x4cc830
void initialise_ui_endc_screens(void)
{
	UI_OBJECT *bar;

	endc_screen = get_screen_ui_object(L"UI\\ENDC.UI");
	fn_set_ui_object_function[endc_screen->type](endc_screen, endc_screen_notify_function);
	set_ui_object_time_function(endc_screen, endc_screen_time_function);
	initialise_race_screen(endc_screen, 1, 0);
	bar = get_ui_object(endc_screen, L"VERTICAL_BOTTOM_BAR");
	fn_set_ui_object_function[bar->type](bar, endc_bar_select_function);
}

// FUNCTION: 0x4cc8a0
UI_OBJECT *get_ui_endc_screen(void)
{
	return endc_screen;
}

// FUNCTION: 0x4cc8b0
void endc_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj) == 1)
	{
		UI_OBJECT *flashing = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_FLASHING");
		UI_OBJECT *moving = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_MOVING");
		UI_OBJECT *bar;
		ENTITY *car;
		int count;
		int i;

		endc_start_graphics(obj);
		fn_set_ui_object_drawable[flashing->type](flashing, 0);
		fn_set_ui_object_drawable[moving->type](moving, 1);
		endc_show_bar(obj, 0);
		reset_time_values(obj);
		endc_set_up_graphics(obj);
		endc_set_title(obj);
		endc_set_position(obj);
		bar = get_ui_object(endc_screen, L"VERTICAL_BOTTOM_BAR");
		fn_set_ui_object_function[bar->type](bar, endc_bar_select_function);
		set_ui_selected_object(bar);
		set_back_event_function_ptr(endc_update);
		count = get_current_competition()->last_car + 1;
		car = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(),
			LIST_TYPE_SESSION_CAR);
		for (i = 0; i < count; i++)
		{
			ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
			int position = get_competition_table_position(((DRIVER_ENTITY *)driver->data)->participant_index);

			if (!((DRIVER_ENTITY *)driver->data)->player_index)
			{
				switch (position)
				{
					case 1:
						play_application_direct_speech(0x9d);
						break;
					case 2:
						play_application_direct_speech(0xa6);
						break;
					case 3:
						play_application_direct_speech(0xaa);
						break;
					default:
						play_application_direct_speech(0xa1);
						break;
				}
			}
			car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
		}
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4cca20
void endc_bar_select_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *graphic;
	void *texture;

	set_ui_object_time_function(get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_1"), 0);
	set_ui_object_time_function(get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_2"), 0);
	set_ui_object_time_function(get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_3"), 0);
	graphic = get_ui_object(endc_screen, L"COMPETITION_CENTRE_GRAPHIC_1");
	fn_set_ui_object_draw_function[graphic->type](graphic, 0);
	graphic = get_ui_object(endc_screen, L"COMPETITION_CENTRE_GRAPHIC_2");
	fn_set_ui_object_draw_function[graphic->type](graphic, 0);
	graphic = get_ui_object(endc_screen, L"COMPETITION_CENTRE_GRAPHIC_3");
	fn_set_ui_object_draw_function[graphic->type](graphic, 0);
	texture = fn_get_ui_object_texture_graphic[graphic->type](graphic);
	if (texture)
	{
		destroy_texture_graphic(texture);
		fn_set_ui_object_texture_graphic[graphic->type](graphic, 0);
	}
	fn_set_ui_object_drawable[graphic->type](graphic, 0);
	if (endc_graphics)
	{
		destroy_texture_graphic_collection(endc_graphics);
		endc_graphics = 0;
	}
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4ccb20
void endc_screen_time_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *flashing;
	UI_OBJECT *moving;

	if (endc_bottom_bar_shown)
		return;
	endc_show_bar(obj, 1);
	flashing = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_FLASHING");
	moving = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_MOVING");
	fn_set_ui_object_drawable[flashing->type](flashing, 1);
	fn_set_ui_object_drawable[moving->type](moving, 0);
}

// FUNCTION: 0x4ccb80
void endc_start_graphics(UI_OBJECT *obj)
{
	UI_OBJECT *area1 = get_ui_object(obj, L"COMPETITION_GRAPHIC_AREA_1");
	UI_OBJECT *area2 = get_ui_object(obj, L"COMPETITION_GRAPHIC_AREA_2");
	UI_OBJECT *area3 = get_ui_object(obj, L"COMPETITION_GRAPHIC_AREA_3");

	fn_set_ui_object_drawable[area1->type](area1, 1);
	fn_set_ui_object_drawable[area2->type](area2, 0);
	fn_set_ui_object_drawable[area3->type](area3, 0);
	set_ui_object_time_function(area1, endc_graphic_area_1_time_function);
}

// FUNCTION: 0x4ccbf0
void endc_graphic_area_1_time_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *area = get_ui_object(endc_screen, L"COMPETITION_CENTRE_GRAPHIC_1");

	if (!fn_get_ui_object_texture_graphic[area->type](area))
		return;
	set_ui_object_time_function(obj, 0);
	area = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_1");
	fn_set_ui_object_drawable[area->type](area, 0);
	area = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_2");
	fn_set_ui_object_drawable[area->type](area, 1);
	{
		UI_OBJECT *area3 = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_3");

		fn_set_ui_object_drawable[area3->type](area3, 0);
	}
	reset_time_values(area);
	set_ui_object_time_function(area, endc_graphic_area_2_time_function);
}

// FUNCTION: 0x4ccc90
void endc_graphic_area_2_time_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *area;

	set_ui_object_time_function(obj, 0);
	area = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_1");
	fn_set_ui_object_drawable[area->type](area, 0);
	area = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_2");
	fn_set_ui_object_drawable[area->type](area, 0);
	area = get_ui_object(endc_screen, L"COMPETITION_GRAPHIC_AREA_3");
	reset_time_values(area);
	fn_set_ui_object_drawable[area->type](area, 1);
}

// FUNCTION: 0x4ccd00
void endc_show_bar(UI_OBJECT *obj, int show)
{
	UI_OBJECT *bar = get_ui_object(obj, L"VERTICAL_BOTTOM_BAR");

	fn_set_ui_object_disabled[bar->type](bar, !show);
	fn_set_ui_object_drawable[bar->type](bar, show);
	endc_bottom_bar_shown = show;
}

// FUNCTION: 0x4ccd40
void endc_set_position_colour(UI_OBJECT *obj, int highlight)
{
	UI_OBJECT *text = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_FLASHING");

	if (highlight == 1)
		fn_set_ui_object_font_colour_start[text->type](text, 0xff, 0xff, 0x99, 0xff);
	else
	{
		RGB_COLOUR colour = fn_get_ui_object_font_colour[text->type](text);

		fn_set_ui_object_font_colour_start[text->type](text, colour.r, colour.g, colour.b, colour.a);
	}
}

// FUNCTION: 0x4ccdc0
void endc_set_up_graphics(UI_OBJECT *obj)
{
	DATABASE_COMPETITION *competition;
	UI_OBJECT *graphic;
	int i;
	wchar_t name[32];

	competition = (DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id()) + 1);
	endc_graphics = create_texture_graphic_collection(get_game_memory_pool(0x46), "GRAPHICS\\GAME\\CMPICON\\GRAPHICS", -1, 2);
	graphic = get_ui_object(obj, L"COMPETITION_CENTRE_GRAPHIC_1");
	fn_set_ui_object_draw_function[graphic->type](graphic, endc_graphic_draw_function);
	fn_set_ui_object_texture_graphic[graphic->type](graphic, 0);
	fn_set_ui_object_clear[graphic->type](graphic, 1);
	fn_set_ui_object_drawable[graphic->type](graphic, 1);
	fn_set_ui_object_item_number2[graphic->type](graphic, (int)competition->icon_filename);
	for (i = 0; i < 3; i++)
	{
		safe_swprintf(name, 32, L"COMPETITION_CENTRE_GRAPHIC_%d", i + 1);
		graphic = get_ui_object(obj, name);
		fn_set_ui_object_texture_graphic[graphic->type](graphic, 0);
		fn_set_ui_object_clear[graphic->type](graphic, 1);
		fn_set_ui_object_drawable[graphic->type](graphic, 1);
	}
}

// FUNCTION: 0x4ccec0
void endc_graphic_draw_function(UI_OBJECT *obj, int arg)
{
	char *filename;
	void *texture;
	int i;
	wchar_t name[32];

	if (((int *)endc_graphics)[3] != 4)
		return;
	fn_set_ui_object_draw_function[obj->type](obj, 0);
	filename = (char *)fn_get_ui_object_item_number2[obj->type](obj);
	fn_set_ui_object_item_number2[obj->type](obj, 0);
	texture = create_texture_graphic_from_collection(get_game_memory_pool(0x46), endc_graphics, filename);
	for (i = 0; i < 3; i++)
	{
		UI_OBJECT *graphic;

		safe_swprintf(name, 32, L"COMPETITION_CENTRE_GRAPHIC_%d", i + 1);
		graphic = get_ui_object(endc_screen, name);
		fn_set_ui_object_texture_graphic[graphic->type](graphic, texture);
		fn_set_ui_object_clear[graphic->type](graphic, 0);
	}
}

// FUNCTION: 0x4ccf70
void endc_set_title(UI_OBJECT *obj)
{
	UI_OBJECT *title = get_ui_object(obj, L"COMPETITION_TITLE_TEXT_AREA");
	DATABASE_COMPETITION *competition =
		(DATABASE_COMPETITION *)(get_linked_list_element_from_id(get_competition_database(), get_gameflow_current_competition_id()) + 1);

	fn_set_ui_object_text[title->type](title, get_text(competition->text));
}

// FUNCTION: 0x4ccfd0
void endc_set_position(UI_OBJECT *obj)
{
	wchar_t text[32];
	UI_OBJECT *moving = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_MOVING");
	UI_OBJECT *flashing = get_ui_object(obj, L"FINAL_POSITION_TEXT_AREA_FLASHING");

	switch (get_competition_table_position(0))
	{
		case 1:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c3), get_text(0x2cd), get_text(0x2de));
			break;
		case 2:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c4), get_text(0x2cb), get_text(0x2de));
			break;
		case 3:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c5), get_text(0x2cc), get_text(0x2de));
			break;
		case 4:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c6), get_text(0x2ce), get_text(0x2de));
			break;
		case 5:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c7), get_text(0x2ce), get_text(0x2de));
			break;
		case 6:
			safe_swprintf(text, 32, L"%s%s %s", get_text(0x2c8), get_text(0x2ce), get_text(0x2de));
			break;
		default:
			safe_swprintf(text, 32, L"Invalid");
#line 781 "\fr3\source\ui\ui_scrns\ui_endc.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("UI_END: Competition End Position Invalid");
			break;
	}
	endc_set_position_colour(obj, 1);
	fn_set_ui_object_text[flashing->type](flashing, text);
	fn_set_ui_object_text[moving->type](moving, text);
}

// FUNCTION: 0x4cd150
void endc_update(void)
{
}
