/* \fr3\source\ui\ui_scrns\ui_playr.c: the player select screen (UI\PLAYR.UI): player 1 or player 2. Names are FR2's;
   its static functions carry a player_ prefix here (match.py keys names across files). */

#include <debug.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>

extern void func_4a2980(UI_OBJECT *obj, int text, int a, int b);
extern void func_4a36a0(UI_OBJECT *screen, int text);
extern void func_4a36b0(UI_OBJECT *screen);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

void player_screen_notify_function(UI_OBJECT *obj, int arg);
void player_button_highlighted_function(UI_OBJECT *obj, int arg);
void player_select_function(UI_OBJECT *obj, int arg);
void player_draw_function(UI_OBJECT *obj, int arg);

UI_OBJECT *ui_player_screen = 0;
int player_button_id = -1;
int p2_controller_connected = -1;
UI_OBJECT *player_button[2];

// FUNCTION: 0x4bd460
void initialise_ui_player_screens(void)
{
	ui_player_screen = get_screen_ui_object(L"UI\\PLAYR.UI");
	fn_set_ui_object_function[ui_player_screen->type](ui_player_screen, player_screen_notify_function);
	fn_set_ui_object_notify_on[ui_player_screen->type](ui_player_screen, 3);
	fn_set_ui_object_draw_function[ui_player_screen->type](ui_player_screen, player_draw_function);
	player_button[0] = get_ui_object(ui_player_screen, L"PLAYER1");
	fn_set_ui_object_item_number[player_button[0]->type](player_button[0], 0);
	fn_set_ui_object_function[player_button[0]->type](player_button[0], player_select_function);
	fn_set_ui_object_highlighted_function[player_button[0]->type](player_button[0], player_button_highlighted_function);
	player_button[1] = get_ui_object(ui_player_screen, L"PLAYER2");
	fn_set_ui_object_item_number[player_button[1]->type](player_button[1], 1);
	fn_set_ui_object_function[player_button[1]->type](player_button[1], player_select_function);
	fn_set_ui_object_highlighted_function[player_button[1]->type](player_button[1], player_button_highlighted_function);
}

// FUNCTION: 0x4bd540
void player_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
		return;
	p2_controller_connected = -1;
	if (player_button_id != -1)
		set_ui_selected_object(player_button[player_button_id]);
	else
		set_ui_selected_object(player_button[0]);
	func_4a2980(obj, 0x1b0, 1, 1);
}

// FUNCTION: 0x4bd5a0
UI_OBJECT *get_ui_player_screen(void)
{
	return ui_player_screen;
}

// FUNCTION: 0x4bd5b0
void player_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	int button_id;

	if (arg)
		return;
	button_id = fn_get_ui_object_item_number[obj->type](obj);
	player_button_id = button_id;
	switch (button_id)
	{
		case 0:
			func_4a36a0(ui_player_screen, 0x62a);
			break;
		case 1:
			func_4a36a0(ui_player_screen, 0x62b);
			break;
		default:
#line 130 "\fr3\source\ui\ui_scrns\ui_playr.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled player index to set help text %d", button_id);
			break;
	}
	func_4a3da0(ui_player_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4bd630
void player_select_function(UI_OBJECT *obj, int arg)
{
	int button_id = fn_get_ui_object_item_number[obj->type](obj);

	add_ui_data_item_int(get_ui_data_output_ptr(), 0x11, button_id);
	if (!button_id)
	{
		play_application_direct_speech(0xbf);
		func_4a36b0(ui_player_screen);
	}
	else
	{
		play_application_direct_speech(0xc0);
		func_4a36b0(ui_player_screen);
	}
}

// FUNCTION: 0x4bd680
void player_draw_function(UI_OBJECT *obj, int arg)
{
}
