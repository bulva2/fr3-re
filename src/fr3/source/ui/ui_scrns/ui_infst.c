/* \fr3\source\ui\ui_scrns\ui_infst.c (name ours, after UI\INFST.UI): the info strip, a title and a line of text shown over
   the current screen. Function names are ours. */

#include <ui_object.h>
#include <ui_sys.h>
#include <ui_scrns.h>

UI_OBJECT *info_strip_screen = 0;
UI_OBJECT *info_strip_area = 0;
int info_strip_shown = 0;
UI_OBJECT *info_strip_message;
UI_OBJECT *info_strip_title;

// FUNCTION: 0x4cff60
void initialise_ui_info_strip_screens(void)
{
	info_strip_screen = get_screen_ui_object(L"UI\\INFST.UI");
	info_strip_area = get_ui_object(info_strip_screen, L"INFO_STRIP_AREA");
	info_strip_title = get_ui_object(info_strip_screen, L"INFS_TITLE");
	info_strip_message = get_ui_object(info_strip_screen, L"INFS_TEXT");
}

// FUNCTION: 0x4cffb0
UI_OBJECT *get_ui_info_strip_screen(void)
{
	return info_strip_screen;
}

// FUNCTION: 0x4cffc0
void show_info_strip(wchar_t *title, wchar_t *message, int reset)
{
	UI_OBJECT *head = get_ui_screen_stack_head();

	if (head)
	{
		if (head != fn_get_ui_object_parent[info_strip_area->type](info_strip_area))
			fn_set_ui_object_parent[info_strip_area->type](info_strip_area, head);
		if (title)
			fn_set_ui_object_text[info_strip_title->type](info_strip_title, title);
		if (message)
			fn_set_ui_object_text[info_strip_message->type](info_strip_message, message);
		if (reset)
			reset_time_values(info_strip_area);
		info_strip_shown = 1;
	}
}

// FUNCTION: 0x4d0040
void hide_info_strip(void)
{
	if (info_strip_shown)
	{
		fn_set_ui_object_parent[info_strip_area->type](info_strip_area, info_strip_screen);
		fn_set_ui_object_text[info_strip_title->type](info_strip_title, L"");
		fn_set_ui_object_text[info_strip_message->type](info_strip_message, L"");
		info_strip_shown = 0;
	}
}

// FUNCTION: 0x4d00a0
void set_info_strip_position(float y)
{
	if (y < 0.5f)
		fn_set_ui_object_virtual_y[info_strip_area->type](info_strip_area, -(0.5f - y));
	else
	{
		float position = y + -0.5f;

		fn_set_ui_object_virtual_y[info_strip_area->type](info_strip_area, position);
	}
}

// FUNCTION: 0x4d0110
int get_info_strip_shown(void)
{
	return info_strip_shown;
}
