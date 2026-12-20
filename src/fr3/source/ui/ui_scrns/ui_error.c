/* \fr3\source\ui\ui_scrns\ui_error.c: the error box, a dark full-screen graphic with a text object on it, shown over
   whatever module is up ("ui_error events"); RETURN closes it again. The file name is from its event list's name,
   the function and variable names are ours. */

#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <rgb.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>

void error_screen_draw_function(UI_OBJECT *obj, int arg);
void error_screen_events(void);
void error_return_pressed(EVENT *event);
void add_error_screen_to_current_module(UI_OBJECT *parent);

UI_OBJECT *error_screen = 0;
UI_OBJECT *error_text = 0;
int error_player;
RGB_COLOUR error_font_colour;

// FUNCTION: 0x4b3270
UI_OBJECT *initialise_ui_error_screens(int player)
{
	error_font_colour.r = 0x64;
	error_font_colour.g = 0x64;
	error_font_colour.b = 0x64;
	error_font_colour.a = 0xff;
	error_screen = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_colour, 0, 0, 0, 0xe0,
		ui_attr_draw_function, error_screen_draw_function,
		ui_attr_drawable, 0,
		ui_attr_end);
	error_text = create_ui_object(UI_TYPE_TEXT,
		ui_attr_parent, error_screen,
		ui_attr_virtual_position, 0.05, 0.1,
		ui_attr_virtual_size, 0.9, 0.55,
		ui_attr_text, L"",
		ui_attr_justify_offset, 0.2, 0.0,
		ui_attr_text_justify, 0,
		ui_attr_font_colour, error_font_colour.r, error_font_colour.g, error_font_colour.b, error_font_colour.a,
		ui_attr_font_type, 1,
		ui_attr_text_word_wrap, 1,
		ui_attr_end);
	return error_screen;
}

// FUNCTION: 0x4b3380
void show_ui_error_screen(wchar_t *text, int player)
{
	if (fn_get_ui_object_drawable[error_screen->type](error_screen))
		return;
	error_player = player;
	add_error_screen_to_current_module(get_ui_module_object_ptr(get_gameflow_current_ui_module_type()));
	set_ui_time_stopped(1);
	fn_set_ui_object_drawable[error_screen->type](error_screen, 1);
	fn_set_ui_object_text[error_text->type](error_text, text);
	push_events(error_screen_events, "ui_error events");
}

// FUNCTION: 0x4b33f0
void hide_ui_error_screen(void)
{
	fn_set_ui_object_drawable[error_screen->type](error_screen, 0);
	pop_events(error_screen_events);
	set_ui_time_stopped(0);
	if (fn_get_ui_object_parent[error_screen->type](error_screen))
		delete_ui_object_from_parents_list(error_screen);
}

// FUNCTION: 0x4b3440
void error_screen_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN, error_player), EVENT_TYPE_PRESSED,
		error_return_pressed, 0);
}

// FUNCTION: 0x4b3480
void error_return_pressed(EVENT *event)
{
	hide_ui_error_screen();
}

// FUNCTION: 0x4b3490
int get_ui_error_screen_drawable(void)
{
	return fn_get_ui_object_drawable[error_screen->type](error_screen);
}

// FUNCTION: 0x4b34b0
void error_screen_draw_function(UI_OBJECT *obj, int arg)
{
}

// FUNCTION: 0x4b34c0
void add_error_screen_to_current_module(UI_OBJECT *parent)
{
	if (fn_get_ui_object_parent[error_screen->type](error_screen))
		delete_ui_object_from_parents_list(error_screen);
	insert_ui_object_into_parents_list(error_screen, parent, search_ui_object_for_last_child(parent));
}
