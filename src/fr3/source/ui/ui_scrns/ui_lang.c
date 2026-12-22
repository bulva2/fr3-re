/* \fr3\source\ui\ui_scrns\ui_lang.c: the language selection screen (UI\LANG.UI). Names are FR2's. */

#include <safestr.h>
#include <debug.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_inter.h>
#include <ui_outpt.h>
#include <ui_init.h>

extern void func_4a2a30(UI_OBJECT *obj, int a, int b);
extern void func_4a3da0(UI_OBJECT *screen, UI_OBJECT *obj, int a, int b, int c);

void language_screen_notify_function(UI_OBJECT *obj, int arg);
void language_button_highlighted_function(UI_OBJECT *obj, int arg);
void language_select_function(UI_OBJECT *obj, int arg);
void language_blank_function(void);

UI_OBJECT *language_screen = 0;
static UI_OBJECT *button[6];

// FUNCTION: 0x4b7180
void initialise_ui_language_screens(void)
{
	int i;
	wchar_t id[32];

	language_screen = get_screen_ui_object(L"UI\\LANG.UI");
	fn_set_ui_object_function[language_screen->type](language_screen, language_screen_notify_function);
	fn_set_ui_object_notify_on[language_screen->type](language_screen, 3);
	for (i = 1; i < 6; i++)
	{
		safe_swprintf(id, 32, L"BUTTON%d", i);
		button[i] = get_ui_object(language_screen, id);
		if (button[i])
		{
			switch (i)
			{
				case 0:
					break;
				case 1:
					fn_set_ui_object_item_number[button[i]->type](button[i], 0);
					break;
				case 2:
					fn_set_ui_object_item_number[button[i]->type](button[i], 2);
					break;
				case 3:
					fn_set_ui_object_item_number[button[i]->type](button[i], 3);
					break;
				case 4:
					fn_set_ui_object_item_number[button[i]->type](button[i], 4);
					break;
				case 5:
					fn_set_ui_object_item_number[button[i]->type](button[i], 5);
					break;
				default:
#line 99 "\fr3\source\ui\ui_scrns\ui_lang.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("unhandled case in ui_options");
					break;
			}
			fn_set_ui_object_function[button[i]->type](button[i], language_select_function);
			fn_set_ui_object_highlighted_function[button[i]->type](button[i], language_button_highlighted_function);
		}
	}
}

// FUNCTION: 0x4b72b0
void language_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *title;

		set_ui_selected_object(button[1]);
		func_4a2a30(obj, 1, 0);
		set_ui_selected_object(button[1]);
		title = get_ui_object(obj, L"TITLE");
		fn_set_ui_object_text_enum[title->type](title, 0x2d8);
		set_back_event_function_ptr(language_blank_function);
	}
	else
		set_back_event_function_ptr(0);
}

// FUNCTION: 0x4b7310
UI_OBJECT *get_ui_language_screen(void)
{
	return language_screen;
}

// FUNCTION: 0x4b7320
void language_button_highlighted_function(UI_OBJECT *obj, int arg)
{
	func_4a3da0(language_screen, obj, 0, 0, 0);
}

// FUNCTION: 0x4b7340
void language_select_function(UI_OBJECT *obj, int arg)
{
	int type;

	reset_ui_object(obj);
	type = fn_get_ui_object_item_number[obj->type](obj);
	add_ui_data_item_int(get_ui_data_output_ptr(), 0x22, type);
	set_game_flow_ui_module_state(2);
}

// FUNCTION: 0x4b7380
void language_blank_function(void)
{
}
