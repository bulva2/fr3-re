/* \fr3\source\ui\ui_scrns\ui_start.c (name ours, after UI\START.UI): the start screen; RETURN moves on. Function names are
   ours, after FR2's screen files. */

#include <dinput.h>
#include <control.h>
#include <ev_push.h>
#include <snd_init.h>
#include <as_spch.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_scrns.h>

extern void func_4a5980(UI_OBJECT *obj);
extern void func_4a59f0(void (*function)(void));

void start_screen_notify_function(UI_OBJECT *obj, int arg);
void start_enter_pressed(EVENT *event);
void start_button_time_function(UI_OBJECT *obj, int arg);
void start_update(void);

UI_OBJECT *start_screen = 0;
int start_play_welcome = 1;
UI_OBJECT *start_button;

// FUNCTION: 0x4c3690
void initialise_ui_start_screens(void)
{
	start_screen = get_screen_ui_object(L"UI\\START.UI");
	fn_set_ui_object_notify_on[start_screen->type](start_screen, 3);
	fn_set_ui_object_function[start_screen->type](start_screen, start_screen_notify_function);
	start_button = get_ui_object(start_screen, L"BUTTON1");
	fn_set_ui_object_text_enum[start_button->type](start_button, 0x243);
}

// FUNCTION: 0x4c36f0
void start_screen_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN, 0), EVENT_TYPE_PRESSED, start_enter_pressed,
		0);
}

// FUNCTION: 0x4c3720
void start_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		set_ui_object_time_length(start_button, 1.0f);
		fn_set_ui_object_colour_t_value_increment_type[start_button->type](start_button, 3);
		fn_set_ui_object_highlighted_font_colour_start[start_button->type](start_button, 0x62, 0x60, 0x56, 0);
		fn_set_ui_object_highlighted_font_colour_end[start_button->type](start_button, 0x62, 0x60, 0x56, 0xff);
		set_ui_object_time_function(start_button, start_button_time_function);
		reset_time_values(start_button);
		func_4a5980(start_button);
		if (start_play_welcome)
		{
			play_application_speech_welcome();
			start_play_welcome = 0;
		}
		push_events(start_screen_events, "UI_START Events");
		func_4a59f0(start_update);
	}
	else
	{
		pop_events(start_screen_events);
		func_4a59f0(0);
	}
}

// FUNCTION: 0x4c3810
UI_OBJECT *get_ui_start_screen(void)
{
	return start_screen;
}

// FUNCTION: 0x4c3820
void start_enter_pressed(EVENT *event)
{
	play_application_2d_sound_effect(1);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4c3840
void start_button_time_function(UI_OBJECT *obj, int arg)
{
	set_ui_object_time_function(obj, 0);
	fn_set_ui_object_highlighted_font_colour_start[start_button->type](start_button, 0x62, 0x60, 0x56, 100);
}

// FUNCTION: 0x4c3870
void start_update(void)
{
}
