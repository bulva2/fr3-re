/* Object 243: draws an object's text: font, justification, rotation, tabs and word wrap.
   \modules5\ui\ui_draw\uifont.c: file name from the binary; names are FR2's, except get_ui_object_current_font_size and get_text_line_count (ours). */

#include <math.h>
#include <string.h>
#include <wchar.h>
#include <debug.h>
#include <fontsys.h>
#include <fpu.h>
#include <ui_object.h>
#include <ui_sys.h>

enum TEXT_JUSTIFY_TYPES
{
	TEXT_JUSTIFY_CENTRE,
	TEXT_JUSTIFY_LEFT_CENTRE,
	TEXT_JUSTIFY_RIGHT_CENTRE,
	TEXT_JUSTIFY_CENTRE_TOP,
	TEXT_JUSTIFY_LEFT_TOP,
	TEXT_JUSTIFY_RIGHT_TOP,
	TEXT_JUSTIFY_CENTRE_BOTTOM,
	TEXT_JUSTIFY_LEFT_BOTTOM,
	TEXT_JUSTIFY_RIGHT_BOTTOM
};

void get_text_position(UI_OBJECT *obj, float *x, float *y, float x1, float y1, float x2, float y2, wchar_t *text, int justify_type, float angle, float *x_origin, float *y_origin, float font_size);
float calculate_tab_position(float x, float tab_width);

// FUNCTION: 0x48e760
void ui_set_object_font(UI_OBJECT *obj)
{
	if (fn_get_ui_object_state[obj->type](obj) == UI_OBJECT_STATE_ON)
	{
		set_font_type(fn_get_ui_object_selected_font_type[obj->type](obj));
		set_font_colour(fn_get_ui_object_selected_font_colour[obj->type](obj));
	}
	else if (fn_get_ui_object_highlighted[obj->type](obj))
	{
		fn_get_ui_object_highlighted_font_colour[obj->type](obj);
		set_font_type(fn_get_ui_object_highlighted_font_type[obj->type](obj));
		set_font_colour(fn_get_ui_object_highlighted_font_colour[obj->type](obj));
	}
	else
	{
		set_font_type(fn_get_ui_object_font_type[obj->type](obj));
		set_font_colour(fn_get_ui_object_font_colour[obj->type](obj));
	}
}

/* The font size for the object's state. */
// FUNCTION: 0x48e7f0
float get_ui_object_current_font_size(UI_OBJECT *obj)
{
	float font_size;

	if (fn_get_ui_object_state[obj->type](obj) == UI_OBJECT_STATE_ON)
		font_size = fn_get_ui_object_selected_font_size[obj->type](obj);
	else if (fn_get_ui_object_highlighted[obj->type](obj))
		font_size = fn_get_ui_object_highlighted_font_size[obj->type](obj);
	else
		font_size = fn_get_ui_object_font_size[obj->type](obj);
	return font_size;
}

// FUNCTION: 0x48e880
int ui_draw_text(UI_OBJECT *obj, float x1, float y1, float x2, float y2)
{
	static wchar_t sub_string[1024];
	wchar_t *text_ptr;
	wchar_t *next_string;
	int text_render_mode;
	float x;
	float y;
	float angle;
	float x_origin;
	float y_origin;
	int justify_type;
	float font_size;
	int ok;

	save_current_font();
	ui_set_object_font(obj);
	font_size = get_ui_object_current_font_size(obj);
	y_origin = 0.0f;
	x_origin = 0.0f;
	if (fn_get_ui_object_text_enum[obj->type](obj) > 0)
	{
		int text_enum = fn_get_ui_object_text_enum[obj->type](obj);

		text_ptr = get_ui_system_text_array()[text_enum];
	}
	else
		text_ptr = fn_get_ui_object_text[obj->type](obj);
	if (!wcslen(text_ptr))
		return 1;
	text_render_mode = fn_get_ui_object_text_render_mode[obj->type](obj);
	angle = fn_get_ui_object_text_rotation[obj->type](obj);
	justify_type = fn_get_ui_object_text_justify[obj->type](obj);
	get_text_position(obj, &x, &y, x1, y1, x2, y2, text_ptr, justify_type, angle, &x_origin, &y_origin, font_size);
	if (wcschr(text_ptr, '\t'))
	{
		float tab_width = fn_get_ui_object_tab_width[obj->type](obj) * fn_get_ui_object_x_size[obj->type](obj);

		ok = get_text_tab_limited_sub_string(sub_string, text_ptr, &next_string);

		while (ok)
		{
			draw_rotated_scaled_text(sub_string, x, y, text_render_mode, x, y, angle, x_origin, y_origin, font_size);
			x = calculate_tab_position(x, tab_width);
			ok = get_text_tab_limited_sub_string(sub_string, next_string, &next_string);
		}
	}
	else if (angle != 0.0f)
		draw_rotated_scaled_text(text_ptr, x, y, text_render_mode, x, y, angle, x_origin, y_origin, font_size);
	else if (!fn_get_ui_object_text_word_wrap[obj->type](obj))
		draw_rotated_scaled_text(text_ptr, x, y, text_render_mode, x, y, angle, x_origin, y_origin, font_size);
	else
	{
		float max_width = x2 - x1;
		float dy;
		int line_count;

		max_width -= fn_get_ui_object_x_justify_offset[obj->type](obj) * max_width * 2.0f;
		line_count = get_text_line_count(text_ptr, max_width);
		if (!line_count)
			return 1;
		dy = get_font_height();
		switch (justify_type)
		{
			case TEXT_JUSTIFY_CENTRE:
			case TEXT_JUSTIFY_LEFT_CENTRE:
			case TEXT_JUSTIFY_RIGHT_CENTRE:
				y -= (line_count - 1.0f) * dy * 0.5f;
				break;
			case TEXT_JUSTIFY_CENTRE_TOP:
			case TEXT_JUSTIFY_LEFT_TOP:
			case TEXT_JUSTIFY_RIGHT_TOP:
				break;
			case TEXT_JUSTIFY_CENTRE_BOTTOM:
			case TEXT_JUSTIFY_LEFT_BOTTOM:
			case TEXT_JUSTIFY_RIGHT_BOTTOM:
				y -= (line_count - 1.0f) * dy;
				break;
			default:
#line 298 "\modules5\ui\ui_draw\uifont.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Invalid Text Justify Type %d", justify_type);
				break;
		}

		ok = get_text_width_limited_sub_string(sub_string, text_ptr, max_width, &next_string);

		while (ok)
		{
			get_text_position(obj, &x, 0, x1, y1, x2, y2, sub_string, justify_type, angle, &x_origin, &y_origin, font_size);
			draw_rotated_scaled_text(sub_string, x, y, text_render_mode, x, y, angle, x_origin, y_origin, font_size);
			y += dy;
			ok = get_text_width_limited_sub_string(sub_string, next_string, max_width, &next_string);
		}
	}
	restore_current_font();
	return 1;
}

/* Where to draw the text, and the origin of its scaling. angle_index is the rotation in quarter turns. */
// FUNCTION: 0x48ebc0
void get_text_position(UI_OBJECT *obj, float *x, float *y, float x1, float y1, float x2, float y2, wchar_t *text, int justify_type, float angle, float *x_origin, float *y_origin, float font_size)
{
	float x_offset;
	float y_offset;
	float mid_x;
	float mid_y;
	float size_x;
	float size_y;
	float length = get_font_string_length(text);
	float height = get_font_height();
	float x_position;
	float y_position;
	int int_x;
	int int_y;
	int angle_index;

	size_x = x2 - x1;
	size_y = y2 - y1;
	mid_x = x1 + size_x * 0.5f;
	mid_y = y1 + size_y * 0.5f;
	if (angle >= -0.02 && angle <= 0.02)
		angle_index = 0;
	else if (angle >= 1.570796326795 - 0.02 && angle <= 1.570796326795 + 0.02)
		angle_index = 1;
	else if (angle >= 3.14159265359 - 0.02 && angle <= 3.14159265359 + 0.02)
		angle_index = 2;
	else
		angle_index = 3;
	switch (justify_type)
	{
		case TEXT_JUSTIFY_CENTRE:
			if (angle_index == 0)
			{
				x_position = mid_x - length * 0.5f;
				y_position = mid_y - height * 0.5f;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - height * 0.5f;
				y_position = mid_y + length * 0.5f;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + length * 0.5f;
				y_position = mid_y + height * 0.5f;
			}
			else
			{
				x_position = mid_x + height * 0.5f;
				y_position = mid_y - length * 0.5f;
			}
			*x_origin = length * 0.5f * font_size;
			*y_origin = height * 0.5f * font_size;
			break;
		case TEXT_JUSTIFY_LEFT_CENTRE:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x - size_x * 0.5f + x_offset;
				y_position = mid_y - height * 0.5f;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - height * 0.5f;
				y_position = mid_y + size_y * 0.5f - x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + size_x * 0.5f - x_offset;
				y_position = mid_y + height * 0.5f;
			}
			else
			{
				x_position = mid_x + height * 0.5f;
				y_position = mid_y - size_y * 0.5f + x_offset;
			}
			*x_origin = 0.0f;
			*y_origin = height * 0.5f * font_size;
			break;
		case TEXT_JUSTIFY_RIGHT_CENTRE:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x + size_x * 0.5f - length - x_offset;
				y_position = mid_y - height * 0.5f;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - height * 0.5f;
				y_position = mid_y - size_y * 0.5f + length + x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x - size_x * 0.5f + length + x_offset;
				y_position = mid_y + height * 0.5f;
			}
			else
			{
				x_position = mid_x + height * 0.5f;
				y_position = mid_y + size_y * 0.5f - length - x_offset;
			}
			*x_origin = length * font_size;
			*y_origin = height * 0.5f * font_size;
			x_position -= 2.0f;
			break;
		case TEXT_JUSTIFY_CENTRE_TOP:
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x - length * 0.5f;
				y_position = mid_y - size_y * 0.5f + y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - size_x * 0.5f + y_offset;
				y_position = mid_y + length * 0.5f;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + length * 0.5f;
				y_position = mid_y + size_y * 0.5f - y_offset;
			}
			else
			{
				x_position = mid_x + size_x * 0.5f - y_offset;
				y_position = mid_y - length * 0.5f;
			}
			*x_origin = length * 0.5f * font_size;
			*y_origin = 0.0f;
			break;
		case TEXT_JUSTIFY_CENTRE_BOTTOM:
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x - length * 0.5f;
				y_position = mid_y + size_y * 0.5f - height - y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x + size_x * 0.5f - height - y_offset;
				y_position = mid_y + length * 0.5f;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + length * 0.5f;
				y_position = mid_y - size_y * 0.5f + height + y_offset;
			}
			else
			{
				x_position = mid_x - size_x * 0.5f + height + y_offset;
				y_position = mid_y - length * 0.5f;
			}
			*x_origin = length * 0.5f * font_size;
			*y_origin = height * font_size;
			y_position -= 2.0f;
			break;
		case TEXT_JUSTIFY_LEFT_TOP:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x - size_x * 0.5f + x_offset;
				y_position = mid_y - size_y * 0.5f + y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - size_x * 0.5f + y_offset;
				y_position = mid_y + size_y * 0.5f - x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + size_x * 0.5f - x_offset;
				y_position = mid_y + size_y * 0.5f - y_offset;
			}
			else
			{
				x_position = mid_x + size_x * 0.5f - y_offset;
				y_position = mid_y - size_y * 0.5f + x_offset;
			}
			*x_origin = 0.0f;
			*y_origin = 0.0f;
			break;
		case TEXT_JUSTIFY_RIGHT_TOP:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x + size_x * 0.5f - length - x_offset;
				y_position = mid_y - size_y * 0.5f + y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x - size_x * 0.5f + y_offset;
				y_position = mid_y - size_y * 0.5f + length + x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x - size_x * 0.5f + length + x_offset;
				y_position = mid_y + size_y * 0.5f - y_offset;
			}
			else
			{
				x_position = mid_x + size_x * 0.5f - y_offset;
				y_position = mid_y + size_y * 0.5f - length - x_offset;
			}
			*x_origin = length * font_size;
			*y_origin = 0.0f;
			x_position -= 2.0f;
			break;
		case TEXT_JUSTIFY_LEFT_BOTTOM:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x - size_x * 0.5f + x_offset;
				y_position = mid_y + size_y * 0.5f - height - y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x + size_x * 0.5f - height - y_offset;
				y_position = mid_y + size_y * 0.5f - x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x + size_x * 0.5f - x_offset;
				y_position = mid_y - size_y * 0.5f + height + y_offset;
			}
			else
			{
				x_position = mid_x - size_x * 0.5f + height + y_offset;
				y_position = mid_y - size_y * 0.5f + x_offset;
			}
			*x_origin = 0.0f;
			*y_origin = height * font_size;
			y_position -= 2.0f;
			break;
		case TEXT_JUSTIFY_RIGHT_BOTTOM:
			x_offset = fn_get_ui_object_x_justify_offset[obj->type](obj);
			y_offset = fn_get_ui_object_y_justify_offset[obj->type](obj);
			x_offset *= fn_get_ui_object_x_size[obj->type](obj);
			y_offset *= fn_get_ui_object_y_size[obj->type](obj);
			if (angle_index == 0)
			{
				x_position = mid_x + size_x * 0.5f - length - x_offset;
				y_position = mid_y + size_y * 0.5f - height - y_offset;
			}
			else if (angle_index == 1)
			{
				x_position = mid_x + size_x * 0.5f - height - y_offset;
				y_position = mid_y - size_y * 0.5f + length + x_offset;
			}
			else if (angle_index == 2)
			{
				x_position = mid_x - size_x * 0.5f + length + x_offset;
				y_position = mid_y - size_y * 0.5f + height + y_offset;
			}
			else
			{
				x_position = mid_x - size_x * 0.5f + height + x_offset;
				y_position = mid_y + size_y * 0.5f - length - y_offset;
			}
			*x_origin = length * font_size;
			*y_origin = height * font_size;
			x_position -= 2.0f;
			y_position -= 2.0f;
			break;
		default:
			x_position = mid_x;
			y_position = mid_y;
			*x_origin = length * 0.5f * font_size;
			*y_origin = height * 0.5f * font_size;
			break;
	}

	float_to_int(x_position, &int_x);
	float_to_int(y_position, &int_y);
	if (x)
	{
		*x = int_x;
		*x_origin += *x;
	}
	if (y)
	{
		*y = int_y;
		*y_origin += *y;
	}
}

// FUNCTION: 0x48f6e0
float calculate_tab_position(float x, float tab_width)
{
	float position = x / tab_width;

	position = ceil(position) * tab_width;
	return position;
}

/* The number of lines the text takes when wrapped to x_size. */
// FUNCTION: 0x48f710
int get_text_line_count(wchar_t *text, float x_size)
{
	static wchar_t sub_string[1024];
	wchar_t *next_string;
	int line_count = 0;
	int ok = get_text_width_limited_sub_string(sub_string, text, x_size, &next_string);

	while (ok)
	{
		line_count++;
		ok = get_text_width_limited_sub_string(sub_string, next_string, x_size, &next_string);
	}

	return line_count;
}
