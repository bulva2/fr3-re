/* Object 272 (file name unknown, between ui_outpt.c and ui_scrns.c): a UI object's text scrolled sideways inside its box,
   repeated with a gap. Name ours. */

#include <rgb.h>
#include <fontsys.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x4a6290
void draw_ui_scrolling_text(UI_OBJECT *obj, int arg)
{
	float old_y1;
	float old_x2;
	int text_length;
	int width;
	int y;
	float old_y2;
	int y2;
	wchar_t *text = fn_get_ui_object_text[obj->type](obj);
	int x;
	int x2;
	int gap_length;

	if (!text)
	{
		int item = fn_get_ui_object_item_number[obj->type](obj);

		if (item >= 0 && item < 0x671)
			text = get_text(item);
	}
	if (text)
	{
		float time_length;
		float old_x1 = ui_viewport.x1;
		int scroll;
		int height;
		int position;
		float t;

		old_y1 = ui_viewport.y1;
		old_x2 = ui_viewport.x2;
		old_y2 = ui_viewport.y2;
		set_font_colour(fn_get_ui_object_font_colour[obj->type](obj));
		set_font_type(fn_get_ui_object_font_type[obj->type](obj));
		text_length = get_font_string_length(text);
		gap_length = get_font_string_length(L"  ");
		t = fn_get_ui_object_position_t_value[obj->type](obj);
		time_length = fn_get_ui_object_position_time_length[obj->type](obj);
		width = fn_get_ui_object_x_size[obj->type](obj);
		height = fn_get_ui_object_y_size[obj->type](obj);
		x = fn_get_ui_object_x[obj->type](obj);
		y = fn_get_ui_object_y[obj->type](obj);
		x2 = x + width;
		y2 = y + height;
		t = 0.0f;
		scroll = text_length * t;
		/* no code comes from this, but without it the locals get other stack slots; the original test is unknown */
		if (text_length)
			time_length = 0.0f;
		position = x - scroll;
		set_ui_viewport(x, y, x2, y2);
		for (; position < x2; position += text_length + gap_length)
			draw_text(text, position, y, 0);
		set_ui_viewport(old_x1, old_y1, old_x2, old_y2);
	}
}
