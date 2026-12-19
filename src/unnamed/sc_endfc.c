/* Game UI, screen UI\ENDFC.UI (file name ours). */

#include <ui_object.h>
#include <ui_sys.h>
#include <screen.h>
#include <fontsys.h>
#include <ui_inter.h>

extern int all_asynchronous_file_loading_finished(void);
extern int func_4a59f0(void (*function)(void));
extern void func_4a5980(UI_OBJECT *obj);
extern int func_428ec0(void);
extern void func_428fa0(void);

void func_4cd1c0(UI_OBJECT *obj, int state);
void func_4cd1f0(UI_OBJECT *obj, int state);
int func_4cd200(void);
void func_4cd260(void);

UI_OBJECT *data_5920c4 = 0;
UI_OBJECT *data_8db560;

// FUNCTION: 0x4cd160
void func_4cd160(void)
{
	data_5920c4 = get_screen_ui_object(L"UI\\ENDFC.UI");
	fn_set_ui_object_function[data_5920c4->type](data_5920c4, func_4cd1c0);
	data_8db560 = get_ui_object(data_5920c4, L"TITLE");
	fn_set_ui_object_function[data_8db560->type](data_8db560, func_4cd1f0);
}

// FUNCTION: 0x4cd1b0
UI_OBJECT *func_4cd1b0(void)
{
	return data_5920c4;
}

// FUNCTION: 0x4cd1c0
void func_4cd1c0(UI_OBJECT *obj, int state)
{
	if (!fn_get_ui_object_drawable[obj->type](obj))
	{
		func_4a59f0(0);
		return;
	}
	all_asynchronous_file_loading_finished();
	func_4a59f0(func_4cd260);
	func_4a5980(data_8db560);
	func_4cd200();
}

// FUNCTION: 0x4cd1f0
void func_4cd1f0(UI_OBJECT *obj, int state)
{
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4cd200
int func_4cd200(void)
{
	RGB_COLOUR colour;

	if (func_428ec0())
	{
		get_screen_width(main_screen);
		get_screen_height(main_screen);
		colour.r = 0xff;
		colour.g = 0;
		colour.b = 0;
		colour.a = 0xff;
		set_font_type(1);
		set_font_colour(colour);
		func_428fa0();
	}
	return 0;
}

// FUNCTION: 0x4cd260
void func_4cd260(void)
{
}
