/* Object 276 (file name unknown; between ui_sbar.c and the screens in \fr3\source\ui): a text box the player types into, with a
   blinking cursor. The box's text is in its TEXT_OBJECT and always ends with the cursor, '_' or ' '. Names are ours.
   Original range 0x4a7780-0x4a7b18. */

#include <string.h>
#include <frametime.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <wstring.h>

#define TEXT_BOX_LENGTH 256
#define CURSOR_BLINK_TIME 0.5f
#define TEXT_JUSTIFY_LEFT 1
#define TEXT_JUSTIFY_RIGHT 2

extern void func_4a46e0(UI_OBJECT *obj, float *width, float *height);

void text_box_time_function(UI_OBJECT *obj, int arg);
void justify_text_box(UI_OBJECT *obj);

float text_box_cursor_time = 0.0f;

// FUNCTION: 0x4a7780
void initialise_text_box(UI_OBJECT *obj)
{
	UI_OBJECT *text_obj;

	fn_set_ui_object_draw_function[obj->type](obj, text_box_time_function);
	text_obj = get_ui_object(obj, L"TEXT_OBJECT");
	fn_set_ui_object_text[text_obj->type](text_obj, L" ");
}

// FUNCTION: 0x4a77c0
void add_text_to_text_box(UI_OBJECT *obj, wchar_t *text)
{
	UI_OBJECT *text_obj = get_ui_object(obj, L"TEXT_OBJECT");
	wchar_t *current = fn_get_ui_object_text[text_obj->type](text_obj);
	wchar_t cursor[2];
	wchar_t old_text[TEXT_BOX_LENGTH];
	wchar_t new_text[TEXT_BOX_LENGTH];

	if (current)
	{
		if ((int)wcslen(current) + 1 >= TEXT_BOX_LENGTH - 1)
		{
			justify_text_box(obj);
			return;
		}
		else
		{
			int length;

			safe_swprintf(old_text, TEXT_BOX_LENGTH, L"%s", current);
			length = wcslen(old_text);
			cursor[0] = old_text[length - 1];
			cursor[1] = 0;
			old_text[length - 1] = 0;
			safe_swprintf(new_text, TEXT_BOX_LENGTH, L"%s%s%s", old_text, text, cursor);
			fn_set_ui_object_text[text_obj->type](text_obj, new_text);
			justify_text_box(obj);
		}
	}
	else
	{
		safe_swprintf(new_text, TEXT_BOX_LENGTH, L"%s", text);
		fn_set_ui_object_text[text_obj->type](text_obj, new_text);
		justify_text_box(obj);
	}
}

/* Shows the end of a text that is wider than the box. */
// FUNCTION: 0x4a78d0
void justify_text_box(UI_OBJECT *obj)
{
	UI_OBJECT *text_obj = get_ui_object(obj, L"TEXT_OBJECT");
	float width;
	float height;

	if (!fn_get_ui_object_text[text_obj->type](text_obj))
		return;
	func_4a46e0(text_obj, &width, &height);
	if (fn_get_ui_object_virtual_x_size[obj->type](obj) > width)
		fn_set_ui_object_text_justify[text_obj->type](text_obj, TEXT_JUSTIFY_LEFT);
	else
		fn_set_ui_object_text_justify[text_obj->type](text_obj, TEXT_JUSTIFY_RIGHT);
}

// FUNCTION: 0x4a7950
void delete_text_box_character(UI_OBJECT *obj)
{
	UI_OBJECT *text_obj = get_ui_object(obj, L"TEXT_OBJECT");
	wchar_t *current = fn_get_ui_object_text[text_obj->type](text_obj);
	wchar_t text[TEXT_BOX_LENGTH];
	int length;

	if (current && (length = wcslen(current)) > 1)
	{
		current[length - 1] = 0;
		safe_swprintf(text, TEXT_BOX_LENGTH, L"%s", current);
		fn_set_ui_object_text[text_obj->type](text_obj, text);
	}
	justify_text_box(obj);
}

// FUNCTION: 0x4a79e0
void text_box_time_function(UI_OBJECT *obj, int arg)
{
	UI_OBJECT *text_obj = get_ui_object(obj, L"TEXT_OBJECT");
	wchar_t *text = fn_get_ui_object_text[text_obj->type](text_obj);
	wchar_t text_cursor[2];

	if (fn_get_ui_object_highlighted[obj->type](obj))
	{
		if (text)
		{
			int length = wcslen(text);
			wchar_t cursor = text[length - 1];

			text_box_cursor_time += frame_time;
			if (text_box_cursor_time > CURSOR_BLINK_TIME)
			{
				text_box_cursor_time = 0.0f;
				if (cursor == L'_')
					cursor = L' ';
				else
					cursor = L'_';
			}
			text[length - 1] = cursor;
		}
		else
		{
			text_cursor[0] = L'_';
			text_cursor[1] = 0;
			fn_set_ui_object_text[text_obj->type](text_obj, text_cursor);
		}
	}
	else
	{
		if (text)
			text[wcslen(text) - 1] = L' ';
		else
		{
			text_cursor[0] = L' ';
			text_cursor[1] = 0;
			fn_set_ui_object_text[text_obj->type](text_obj, text_cursor);
		}
	}
}

/* The box's text without the cursor. */
// FUNCTION: 0x4a7ae0
void get_text_box_text(UI_OBJECT *obj, char *text)
{
	UI_OBJECT *text_obj = get_ui_object(obj, L"TEXT_OBJECT");

	wchar_to_char(text, fn_get_ui_object_text[text_obj->type](text_obj));
	text[strlen(text) - 1] = 0;
}
