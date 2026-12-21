/* ui_ntqm.c (named after its screen, UI\NTQM.UI): the network game a quick match found, to accept or to look at the next one.
   Names are ours, after FR2's screen files. Original range 0x4cd870-0x4cdef6. */

#include <safestr.h>
#include <rgb.h>
#include <screen.h>
#include <linklist.h>
#include <gametype.h>
#include <db_track.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <network.h>

extern void func_419590(float x1, float y1, float x2, float y2, RGB_COLOUR colour, float thickness);
extern int func_431d10(NETWORK_SESSION *session, int index);
extern int func_431d70(NETWORK_SESSION *session);
extern int func_431d80(NETWORK_SESSION *session);
extern wchar_t *func_431da0(NETWORK_SESSION *session);
extern NETWORK_SESSION *func_433f90(NETWORK_SESSION_SEARCH *search);
extern NETWORK_SESSION_SEARCH *func_492a10(void);
extern void func_49c230(int module);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern void func_4a5980(UI_OBJECT *obj);
extern void func_4a59f0(void (*function)(void));
extern LINKED_LIST *get_track_database(void);

#define QUICK_MATCH_TEXT_LENGTH 256
#define NUM_QUICK_MATCH_LINES 4

void quick_match_set_bar_positions(void);
void quick_match_screen_notify_function(UI_OBJECT *obj, int arg);
void quick_match_select_function(UI_OBJECT *obj, int arg);
void quick_match_button_highlighted_function(UI_OBJECT *obj, int arg);
void quick_match_back_function(void);
void quick_match_draw_function(UI_OBJECT *obj, int arg);
void quick_match_update_info(void);

UI_OBJECT *quick_match_screen = 0;
NETWORK_SESSION *quick_match_session = 0;
float quick_match_line_y[NUM_QUICK_MATCH_LINES];			/* between the bars, in pixels */

// FUNCTION: 0x4cd870
void initialise_ui_quick_match_screens(void)
{
	UI_OBJECT *obj;

	quick_match_screen = get_screen_ui_object(L"UI\\NTQM.UI");
	fn_set_ui_object_function[quick_match_screen->type](quick_match_screen, quick_match_screen_notify_function);
	obj = get_ui_object(quick_match_screen, L"ACCEPT_GAME");
	fn_set_ui_object_item_number[obj->type](obj, 1);
	fn_set_ui_object_function[obj->type](obj, quick_match_select_function);
	fn_set_ui_object_highlighted_function[obj->type](obj, quick_match_button_highlighted_function);
	obj = get_ui_object(quick_match_screen, L"NEXT_GAME");
	fn_set_ui_object_item_number[obj->type](obj, 0);
	fn_set_ui_object_function[obj->type](obj, quick_match_select_function);
	fn_set_ui_object_highlighted_function[obj->type](obj, quick_match_button_highlighted_function);
	quick_match_set_bar_positions();
	obj = get_ui_object(quick_match_screen, L"CONNECTION_STATUS_INFO_BAR");
	fn_set_ui_object_drawable[obj->type](obj, 0);
	obj = get_ui_object(quick_match_screen, L"LINE_PLOTER");
	fn_set_ui_object_draw_function[obj->type](obj, quick_match_draw_function);
}

// FUNCTION: 0x4cd950
UI_OBJECT *get_ui_quick_match_screen(void)
{
	return quick_match_screen;
}

// FUNCTION: 0x4cd960
void quick_match_set_bar_positions(void)
{
	UI_OBJECT *bars[8];
	float y;
	float size;
	int line;
	int loop;

	bars[0] = get_ui_object(quick_match_screen, L"INFO_BAR");
	bars[1] = get_ui_object(quick_match_screen, L"TRACK_INFO_BAR");
	bars[2] = get_ui_object(quick_match_screen, L"LAPS_INFO_BAR");
	bars[3] = get_ui_object(quick_match_screen, L"VEHICLE_CLASS_INFO_BAR");
	bars[4] = get_ui_object(quick_match_screen, L"COLLISION_INFO_BAR");
	bars[5] = get_ui_object(quick_match_screen, L"PLAYERS_INFO_BAR");
	bars[6] = get_ui_object(quick_match_screen, L"GAME_STATUS_INFO_BAR");
	bars[7] = get_ui_object(quick_match_screen, L"CONNECTION_STATUS_INFO_BAR");
	y = fn_get_ui_object_virtual_y_end[bars[2]->type](bars[2]);
	size = fn_get_ui_object_virtual_y_size[bars[2]->type](bars[2]);
	y += size;
	fn_set_ui_object_virtual_y[bars[3]->type](bars[3], y);
	fn_set_ui_object_virtual_y[bars[4]->type](bars[4], y);
	quick_match_line_y[0] = get_screen_height(main_screen) * y;
	line = 1;
	y = fn_get_ui_object_virtual_y_end[bars[5]->type](bars[5]);
	for (loop = 5; loop < 8; loop++)
	{
		fn_set_ui_object_virtual_y[bars[loop]->type](bars[loop], y);
		y += fn_get_ui_object_virtual_y_size[bars[loop]->type](bars[loop]);
		if (line < 5)
			quick_match_line_y[line++] = get_screen_height(main_screen) * y;
	}
}

// FUNCTION: 0x4cdad0
void quick_match_screen_notify_function(UI_OBJECT *obj, int arg)
{
	NETWORK_SESSION_SEARCH *search;

	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	func_4a2980(quick_match_screen, 0x3ee, 1, 1);
	quick_match_session = 0;
	search = func_492a10();
	if (!search)
		return;
	quick_match_session = func_433f90(search);
	quick_match_update_info();
	func_4a5980(get_ui_object(quick_match_screen, L"ACCEPT_GAME"));
	func_4a59f0(quick_match_back_function);
}

// FUNCTION: 0x4cdb40
void quick_match_select_function(UI_OBJECT *obj, int arg)
{
	int item_number = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x2c, item_number);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4cdb70
void quick_match_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	func_4a3da0(quick_match_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4cdb90
void quick_match_back_function(void)
{
	func_4a59f0(0);
	func_49c230(UI_MODULE_NET_MENU);
}

// FUNCTION: 0x4cdbb0
void quick_match_draw_function(UI_OBJECT *obj, int arg)
{
	RGB_COLOUR colour;
	float thickness;
	float width = (float)get_screen_width(main_screen);
	int loop;

	colour.r = 0;
	colour.g = 0;
	colour.b = 0;
	colour.a = 0xff;
	thickness = get_screen_height(main_screen) * 0.001041f;
	for (loop = 0; loop < NUM_QUICK_MATCH_LINES; loop++)
		func_419590(0.0f, quick_match_line_y[loop], width, quick_match_line_y[loop], colour, thickness);
}

// FUNCTION: 0x4cdc30
void quick_match_update_info(void)
{
	wchar_t text[QUICK_MATCH_TEXT_LENGTH];
	UI_OBJECT *bar = get_ui_object(quick_match_screen, L"INFO_BAR");
	DATABASE_TRACK *track_data;
	int car_group;
	int players;
	int max_players;
	wchar_t *setting;

	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %s", get_text(0x386), func_431da0(quick_match_session));
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"TRACK_INFO_BAR");
	track_data = (DATABASE_TRACK *)(get_linked_list_element_from_id(get_track_database(), func_431d10(quick_match_session, 0)) + 1);
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %s", get_text(0x1d5), get_text(track_data->text_enum));
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"VEHICLE_CLASS_INFO_BAR");
	car_group = func_431d10(quick_match_session, 1);
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %s", get_text(0x1d1), get_text(car_group_info[car_group].car_group_enum));
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"PLAYERS_INFO_BAR");
	max_players = func_431d80(quick_match_session);
	players = func_431d70(quick_match_session);
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %d/%d", get_text(0x3ea), players, max_players);
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"LAPS_INFO_BAR");
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %d", get_text(0x195), func_431d10(quick_match_session, 4));
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"COLLISION_INFO_BAR");
	if (func_431d10(quick_match_session, 3))
		setting = get_text(0x2ba);
	else
		setting = get_text(0x2b8);
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %s", get_text(0x379), setting);
	fn_set_ui_object_text[bar->type](bar, text);
	bar = get_ui_object(quick_match_screen, L"GAME_STATUS_INFO_BAR");
	if (func_431d10(quick_match_session, 9))
		setting = get_text(0x3f2);
	else
		setting = get_text(0x3f1);
	safe_swprintf(text, QUICK_MATCH_TEXT_LENGTH, L"%s: %s", get_text(0x3eb), setting);
	fn_set_ui_object_text[bar->type](bar, text);
}
