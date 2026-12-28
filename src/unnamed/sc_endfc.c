/* Game UI, screen UI\ENDFC.UI (file name ours). */

#include <ui_object.h>
#include <ui_sys.h>
#include <screen.h>
#include <fontsys.h>
#include <ui_inter.h>
#include <ui_init.h>

extern int all_asynchronous_file_loading_finished(void);
extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);

void endfc_screen_notify_function(UI_OBJECT *obj, int state);
void endfc_title_function(UI_OBJECT *obj, int state);
int draw_endfc_screen(void);
void endfc_back_function(void);

UI_OBJECT *data_5920c4 = 0;
UI_OBJECT *data_8db560;

// FUNCTION: 0x4cd160
void initialise_ui_endfc_screens(void)
{
	data_5920c4 = get_screen_ui_object(L"UI\\ENDFC.UI");
	fn_set_ui_object_function[data_5920c4->type](data_5920c4, endfc_screen_notify_function);
	data_8db560 = get_ui_object(data_5920c4, L"TITLE");
	fn_set_ui_object_function[data_8db560->type](data_8db560, endfc_title_function);
}

// FUNCTION: 0x4cd1b0
UI_OBJECT *get_ui_endfc_screen(void)
{
	return data_5920c4;
}

// FUNCTION: 0x4cd1c0
void endfc_screen_notify_function(UI_OBJECT *obj, int state)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
	{
		set_back_event_function_ptr(0);
		return;
	}
	all_asynchronous_file_loading_finished();
	set_back_event_function_ptr(endfc_back_function);
	set_ui_selected_object(data_8db560);
	draw_endfc_screen();
}

// FUNCTION: 0x4cd1f0
void endfc_title_function(UI_OBJECT *obj, int state)
{
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4cd200
int draw_endfc_screen(void)
{
	RGB_COLOUR colour;

	if (begin_2d_rendering())
	{
		get_screen_width(main_screen);
		get_screen_height(main_screen);
		colour.r = 0xff;
		colour.g = 0;
		colour.b = 0;
		colour.a = 0xff;
		set_font_type(1);
		set_font_colour(colour);
		end_2d_rendering();
	}
	return 0;
}

// FUNCTION: 0x4cd260
void endfc_back_function(void)
{
}
