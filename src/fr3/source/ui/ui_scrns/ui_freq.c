/* \fr3\source\ui\ui_scrns\ui_freq.c: the frequency test screen (UI\FREQ.UI), four buttons and a test screen whose
   countdown is drawn from its colour fade. Names are ours, after FR2's screen files. */

#include <debug.h>
#include <safestr.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_init.h>

extern void func_4a2a30(UI_OBJECT *obj, int a, int b);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);
extern int data_59179c;

#define NUM_FREQ_BUTTONS 5

void freq_screen_notify_function(UI_OBJECT *obj, int arg);
void freq_button_highlighted_function(UI_OBJECT *obj, int arg);
void freq_select_function(UI_OBJECT *obj, int arg);
void freq_test_screen_time_function(UI_OBJECT *obj, int arg);
void freq_test_screen_draw_function(UI_OBJECT *obj, int arg);
void freq_blank_function(void);

UI_OBJECT *freq_screen = 0;
UI_OBJECT *freq_timer;
UI_OBJECT *freq_buttons[NUM_FREQ_BUTTONS];
UI_OBJECT *freq_test_screen;

// FUNCTION: 0x4b3f20
void initialise_ui_freq_screens(void)
{
	int i;
	wchar_t name[32];

	freq_screen = get_screen_ui_object(L"UI\\FREQ.UI");
	fn_set_ui_object_function[freq_screen->type](freq_screen, freq_screen_notify_function);
	fn_set_ui_object_notify_on[freq_screen->type](freq_screen, 3);
	freq_test_screen = get_ui_object(freq_screen, L"TESTSCREEN");
	fn_set_ui_object_draw_function[freq_test_screen->type](freq_test_screen, freq_test_screen_draw_function);
	freq_timer = get_ui_object(freq_screen, L"TESTSCREENTIMER");
	for (i = 1; i < NUM_FREQ_BUTTONS; i++)
	{
		safe_swprintf(name, 32, L"BUTTON%d", i);
		freq_buttons[i] = get_ui_object(freq_screen, name);
		if (freq_buttons[i])
		{
			fn_set_ui_object_item_number[freq_buttons[i]->type](freq_buttons[i], i);
			fn_set_ui_object_function[freq_buttons[i]->type](freq_buttons[i], freq_select_function);
			fn_set_ui_object_highlighted_function[freq_buttons[i]->type](freq_buttons[i], freq_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4b4010
void freq_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *title;

		fn_set_ui_object_drawable[freq_test_screen->type](freq_test_screen, 0);
		fn_set_ui_object_texture_graphic[freq_screen->type](freq_screen,
			get_texture_graphic_from_filename("GRAPHICS\\GAME\\BKGNDS\\F150.PSD"));
		fn_set_ui_object_texture_graphic[freq_test_screen->type](freq_test_screen,
			get_texture_graphic_from_filename("GRAPHICS\\GAME\\BKGNDS\\FAIRLAN4.PSD"));
		set_ui_selected_object(freq_buttons[1]);
		func_4a2a30(obj, 1, 0);
		set_ui_selected_object(freq_buttons[1]);
		title = get_ui_object(freq_screen, L"TITLE");
		fn_set_ui_object_text[title->type](title, get_text(0x51b));
		func_4a2a30(freq_test_screen, 1, 0);
		title = get_ui_object(freq_test_screen, L"TEST_SCREEN_TITLE");
		fn_set_ui_object_text[title->type](title, get_text(0x29e));
		fn_set_ui_object_colour[obj->type](obj, 0xff, 0xff, 0xff, 0xff);
		set_back_event_function_ptr(freq_blank_function);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4b4130
UI_OBJECT *get_ui_freq_screen(void)
{
	return freq_screen;
}

// FUNCTION: 0x4b4140
void freq_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *screen;

	if (fn_get_ui_object_drawable[freq_test_screen->type](freq_test_screen))
		screen = freq_test_screen;
	else
		screen = freq_screen;
	func_4a3da0(screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4b41a0
void freq_select_function(UI_OBJECT *obj, int arg)
{
	int item;

	reset_ui_object(obj);
	item = fn_get_ui_object_item_number[obj->type](obj);
	switch (item)
	{
		case 1:
			set_game_flow_ui_module_state(2);
			break;
		case 2:
			fn_set_ui_object_colour_start[freq_test_screen->type](freq_test_screen, 0xff, 0xff, 0xff, 0xff);
			fn_set_ui_object_colour_end[freq_test_screen->type](freq_test_screen, 0xff, 0xff, 0xff, 0xff);
			reset_time_values(freq_test_screen);
			fn_set_ui_object_drawable[freq_test_screen->type](freq_test_screen, 1);
			set_ui_object_time_function(freq_test_screen, freq_test_screen_time_function);
			set_ui_object_time_length(freq_test_screen, 10.0f);
			set_ui_selected_object(freq_buttons[4]);
			break;
		case 3:
			set_game_flow_ui_module_state(2);
			break;
		case 4:
			set_game_flow_ui_module_state(2);
			break;
		default:
#line 261 "\fr3\source\ui\ui_scrns\ui_freq.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandled button press %d", item);
			break;
	}
}

// FUNCTION: 0x4b4280
void freq_test_screen_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	data_59179c = 1;
	fn_set_ui_object_drawable[freq_test_screen->type](freq_test_screen, 0);
	set_ui_selected_object(freq_buttons[1]);
}

// FUNCTION: 0x4b42b0
void freq_test_screen_draw_function(UI_OBJECT *obj, int arg)
{
	wchar_t text[3];

	safe_swprintf(text, 3, L"%d", (int)(fn_get_ui_object_colour_time_length[freq_test_screen->type](freq_test_screen)
		- fn_get_ui_object_colour_start_time[freq_test_screen->type](freq_test_screen) + 1.0f));
	fn_set_ui_object_text[freq_timer->type](freq_timer, text);
}

// FUNCTION: 0x4b4320
void freq_blank_function(void)
{
}
