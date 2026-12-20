/* \fr3\source\ui\ui_scrns\ui_gamef.c: the game mode menu (UI\GAMEF.UI; UI module 19, in practice the main menu), seven buttons (BUTTON6 does not exist, so the
   names skip one) with a menu bar that slides to the highlighted one. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <as_spch.h>
#include <safestr.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>

extern int func_49c610(void);
extern void func_49a7b0(int value);
extern char func_49ca80(void);
extern void func_49caa0(int value);
extern int func_4a18d0(void);
extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a5980(UI_OBJECT *obj);
extern void func_4b80c0(wchar_t *text, int a, UI_OBJECT_NOTIFY_FUNCTION function, int b);
extern void func_4b8560(void);
extern void func_4b8690(wchar_t *text);
extern void func_4b8720(wchar_t *text, wchar_t *title);

#define NUM_GAMEF_BUTTONS 8

void gamef_screen_notify_function(UI_OBJECT *obj, int arg);
void gamef_button_highlighted_function(UI_OBJECT *obj, int arg);
void gamef_select_function(UI_OBJECT *obj, int arg);
void gamef_quit_function(UI_OBJECT *obj, int arg);
void gamef_screen_draw_function(UI_OBJECT *obj, int arg);
void gamef_message_function(UI_OBJECT *obj, int arg);

UI_OBJECT *gamef_menu_bar = 0;
UI_OBJECT *gamef_screen = 0;
int gamef_button_text[NUM_GAMEF_BUTTONS] = { 0, 0xbc, 0xbe, 0xba, 0xbb, 0x123, 0xbf, 0xb8 };
int gamef_current_button = 0;
int gamef_selected_option = -1;
UI_OBJECT *gamef_buttons[NUM_GAMEF_BUTTONS];
int gamef_message_shown;

// FUNCTION: 0x4b4330
void initialise_ui_gamef_screens(void)
{
	int i;
	int number;
	UI_OBJECT *version_info;
	wchar_t name[32];

	gamef_message_shown = 0;
	gamef_current_button = 2;
	gamef_screen = get_screen_ui_object(L"UI\\GAMEF.UI");
	fn_set_ui_object_notify_on[gamef_screen->type](gamef_screen, 3);
	fn_set_ui_object_function[gamef_screen->type](gamef_screen, gamef_screen_notify_function);
	fn_set_ui_object_draw_function[gamef_screen->type](gamef_screen, gamef_screen_draw_function);
	gamef_menu_bar = get_ui_object(gamef_screen, L"MENUBAR");
	version_info = get_ui_object(gamef_screen, L"GAME_VERSION_INFO");
	fn_set_ui_object_drawable[version_info->type](version_info, 0);
	number = 1;
	for (i = 1; i < NUM_GAMEF_BUTTONS; i++)
	{
		gamef_buttons[i] = 0;
		if (i == 6)
			continue;
		safe_swprintf(name, 32, L"BUTTON%d", number);
		gamef_buttons[i] = get_ui_object(gamef_screen, name);
		if (gamef_buttons[i])
		{
			fn_set_ui_object_colour_t_value_increment_type[gamef_buttons[i]->type](gamef_buttons[i], 3);
			fn_set_ui_object_drawable[gamef_buttons[i]->type](gamef_buttons[i], 1);
			fn_set_ui_object_item_number[gamef_buttons[i]->type](gamef_buttons[i], i);
			fn_set_ui_object_function[gamef_buttons[i]->type](gamef_buttons[i], gamef_select_function);
			fn_set_ui_object_highlighted_function[gamef_buttons[i]->type](gamef_buttons[i], gamef_button_highlighted_function);
			fn_set_ui_object_text_enum[gamef_buttons[i]->type](gamef_buttons[i], gamef_button_text[i]);
		}
		number++;
	}
}

// FUNCTION: 0x4b4490
void gamef_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	func_49c610();
	gamef_selected_option = -1;
	func_4a5980(gamef_buttons[gamef_current_button]);
	func_4a2980(obj, 0x1aa, 1, 1);
	if (!func_4a18d0())
		func_4b8690(get_text(0x46d));
	if (func_49ca80())
	{
		func_4b80c0(get_text(0x40f), 0, gamef_message_function, 1);
		func_49caa0(0);
	}
}

// FUNCTION: 0x4b4530
UI_OBJECT *get_ui_gamef_screen(void)
{
	return gamef_screen;
}

// FUNCTION: 0x4b4540
void gamef_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	if (arg)
		return;
	gamef_current_button = fn_get_ui_object_item_number[obj->type](obj);
	fn_set_ui_object_x_start[gamef_menu_bar->type](gamef_menu_bar, fn_get_ui_object_x_end[gamef_menu_bar->type](gamef_menu_bar));
	fn_set_ui_object_y_start[gamef_menu_bar->type](gamef_menu_bar, fn_get_ui_object_y_end[gamef_menu_bar->type](gamef_menu_bar));
	fn_set_ui_object_x_end[gamef_menu_bar->type](gamef_menu_bar, fn_get_ui_object_x_end[obj->type](obj));
	fn_set_ui_object_y_end[gamef_menu_bar->type](gamef_menu_bar, fn_get_ui_object_y_end[obj->type](obj));
	reset_position_time_values(gamef_menu_bar);
}

// FUNCTION: 0x4b4620
void gamef_select_function(UI_OBJECT *obj, int arg)
{
	int type = fn_get_ui_object_item_number[obj->type](obj);

	if (type == 7)
	{
		reset_ui_object(gamef_screen);
		func_4b80c0(get_text(0xb9), 1, gamef_quit_function, 1);
		func_4b8720(get_text(0x2b9), get_text(0x2aa));
	}
	else
	{
		add_ui_data_item_int(get_ui_data_output_ptr(), 0x1b, type);
		func_4a36b0(gamef_screen);
	}
	switch (type)
	{
		case 1:
			play_application_direct_speech(0xc2);
			break;
		case 2:
			play_application_direct_speech(0xc4);
			break;
		case 3:
			play_application_direct_speech(0xba);
			break;
		case 4:
			play_application_direct_speech(0xbd);
			break;
		case 5:
			play_application_direct_speech(0xae);
			break;
		case 6:
			break;
		case 7:
			play_application_direct_speech(0xb6);
			break;
		default:
#line 387 "\fr3\source\ui\ui_scrns\ui_gamef.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unhandled gameflow type for speech %d", type);
			break;
	}
}

// FUNCTION: 0x4b4730
void gamef_quit_function(UI_OBJECT *obj, int arg)
{
	int item = fn_get_ui_object_item_number[obj->type](obj);

	func_4b8560();
	switch (item)
	{
		case 0x64:
			func_49a7b0(0);
			break;
		case 0x65:
			break;
		default:
			func_49a7b0(0);
			break;
	}
}

// FUNCTION: 0x4b4760
void gamef_screen_draw_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4b4770
void gamef_message_function(UI_OBJECT *obj, int arg)
{
	func_4b8560();
}
