/* Object 197: areas' text and fonts.
   \modules5\ui\ui_obj\area\ar_txt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <ui_object.h>

extern MEMORY_POOL ui_memory_pool;
extern float get_ui_object_bounded_colour_t_value(UI_OBJECT *obj);

// FUNCTION: 0x484040
void set_area_ui_object_text(UI_OBJECT *obj, wchar_t *text)
{
	AREA_UI_OBJECT *area = obj->data.area;

	if (text)
	{
		int length = wcslen(text);

		if (area->text)
		{
			if (wcslen(area->text) < length)
			{
				safe_free(ui_memory_pool, area->text);
				area->text = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
			}
		}
		else
			area->text = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
		safe_wcscpy(area->text, length + 1, text);
	}
	else if (area->text)
	{
		if (area->text)	/* sic: tested twice */
			memset(area->text, 0, 4);
	}
}

// FUNCTION: 0x484100
wchar_t *get_area_ui_object_text(UI_OBJECT *obj)
{
	return obj->data.area->text;
}

// FUNCTION: 0x484110
void set_area_ui_object_text_enum(UI_OBJECT *obj, int text_enum)
{
	obj->data.area->text_enum = text_enum;
}

// FUNCTION: 0x484120
int get_area_ui_object_text_enum(UI_OBJECT *obj)
{
	return obj->data.area->text_enum;
}

// FUNCTION: 0x484130
void set_area_ui_object_text_render_mode(UI_OBJECT *obj, int mode)
{
	obj->data.area->text_render_mode = mode;
}

// FUNCTION: 0x484160
int get_area_ui_object_text_render_mode(UI_OBJECT *obj)
{
	return obj->data.area->text_render_mode;
}

// FUNCTION: 0x484170
void set_area_ui_object_add_text(UI_OBJECT *obj, wchar_t *text)
{
	wchar_t *temp_text;
	int text_length;
	int length;
	AREA_UI_OBJECT *area = obj->data.area;

	if (!area->text || !wcslen(area->text))
	{
		fn_set_ui_object_text[obj->type](obj, text);
		return;
	}
	length = wcslen(text);
	text_length = wcslen(area->text);
	temp_text = safe_malloc_aligned_memory(ui_memory_pool, (text_length + length) * 2 + 2, 0);
	safe_wcscpy(temp_text, text_length + length + 1, area->text);
	safe_wcscat(temp_text, text_length + length + 1, text);
	fn_set_ui_object_text[obj->type](obj, temp_text);
	safe_free(ui_memory_pool, temp_text);
}

// FUNCTION: 0x484230
void set_area_ui_object_text_justify(UI_OBJECT *obj, int justify)
{
	obj->data.area->text_justify = justify;
}

// FUNCTION: 0x484260
int get_area_ui_object_text_justify(UI_OBJECT *obj)
{
	return obj->data.area->text_justify;
}

// FUNCTION: 0x484270
void set_area_ui_object_text_rotation(UI_OBJECT *obj, float rotation)
{
	obj->data.area->text_rotation = rotation;
}

// FUNCTION: 0x484290
float get_area_ui_object_text_rotation(UI_OBJECT *obj)
{
	return obj->data.area->text_rotation;
}

// FUNCTION: 0x4842a0
void set_area_ui_object_text_word_wrap(UI_OBJECT *obj, int word_wrap)
{
	obj->data.area->text_word_wrap = word_wrap;
}

// FUNCTION: 0x4842d0
int get_area_ui_object_text_word_wrap(UI_OBJECT *obj)
{
	return obj->data.area->text_word_wrap;
}

// FUNCTION: 0x4842e0
void set_area_ui_object_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.area->font_type = font_type;
}

// FUNCTION: 0x4842f0
int get_area_ui_object_font_type(UI_OBJECT *obj)
{
	return obj->data.area->font_type;
}

// FUNCTION: 0x484300
void set_area_ui_object_tab_width(UI_OBJECT *obj, float tab_width)
{
	obj->data.area->tab_width = tab_width;
}

// FUNCTION: 0x484320
float get_area_ui_object_tab_width(UI_OBJECT *obj)
{
	return obj->data.area->tab_width;
}

// FUNCTION: 0x484330
void set_area_ui_object_font_size(UI_OBJECT *obj, float size)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->font_size_end = size;
	area->font_size_start = size;
}

// FUNCTION: 0x484350
float get_area_ui_object_font_size(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;

	if (!area->basic.animating_flag[UI_TIME_POSITION])
		return area->font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (area->font_size_end - area->font_size_start) + area->font_size_start;
}

// FUNCTION: 0x4843b0
void set_area_ui_object_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.area->font_size_end = size;
}

// FUNCTION: 0x4843d0
float get_area_ui_object_font_size_end(UI_OBJECT *obj)
{
	return obj->data.area->font_size_end;
}

// FUNCTION: 0x4843e0
void set_area_ui_object_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.area->font_size_start = size;
}

// FUNCTION: 0x484400
float get_area_ui_object_font_size_start(UI_OBJECT *obj)
{
	return obj->data.area->font_size_start;
}

// FUNCTION: 0x484410
void set_area_ui_object_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->font_colour_end.r = red;
	area->font_colour_end.g = green;
	area->font_colour_end.b = blue;
	area->font_colour_end.a = alpha;
	area->font_colour_start.r = red;
	area->font_colour_start.g = green;
	area->font_colour_start.b = blue;
	area->font_colour_start.a = alpha;
}

// FUNCTION: 0x484450
void set_area_ui_object_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->font_colour_end.r = red;
	area->font_colour_end.g = green;
	area->font_colour_end.b = blue;
	area->font_colour_end.a = alpha;
}

// FUNCTION: 0x484480
void set_area_ui_object_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->font_colour_start.r = red;
	area->font_colour_start.g = green;
	area->font_colour_start.b = blue;
	area->font_colour_start.a = alpha;
}

// FUNCTION: 0x4844b0
RGB_COLOUR get_area_ui_object_font_colour(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (area->basic.animating_flag)	/* sic: always true */
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = 1.0f;
	red = area->font_colour_end.r - area->font_colour_start.r;
	green = area->font_colour_end.g - area->font_colour_start.g;
	blue = area->font_colour_end.b - area->font_colour_start.b;
	alpha = area->font_colour_end.a - area->font_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = area->font_colour_start.r + red;
	colour.g = area->font_colour_start.g + green;
	colour.b = area->font_colour_start.b + blue;
	colour.a = area->font_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x4845d0
RGB_COLOUR get_area_ui_object_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->font_colour_end;
}

// FUNCTION: 0x4845e0
RGB_COLOUR get_area_ui_object_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->font_colour_start;
}

// FUNCTION: 0x4845f0
void set_area_ui_object_highlighted_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.area->highlighted_font_type = font_type;
}

// FUNCTION: 0x484600
int get_area_ui_object_highlighted_font_type(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_font_type;
}

// FUNCTION: 0x484610
void set_area_ui_object_highlighted_font_size(UI_OBJECT *obj, float size)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_font_size_end = size;
	area->highlighted_font_size_start = size;
}

// FUNCTION: 0x484630
float get_area_ui_object_highlighted_font_size(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;

	if (!area->basic.animating_flag[UI_TIME_POSITION])
		return area->highlighted_font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (area->highlighted_font_size_end - area->highlighted_font_size_start) + area->highlighted_font_size_start;
}

// FUNCTION: 0x484690
void set_area_ui_object_highlighted_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.area->highlighted_font_size_end = size;
}

// FUNCTION: 0x4846b0
float get_area_ui_object_highlighted_font_size_end(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_font_size_end;
}

// FUNCTION: 0x4846c0
void set_area_ui_object_highlighted_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.area->highlighted_font_size_start = size;
}

// FUNCTION: 0x4846e0
float get_area_ui_object_highlighted_font_size_start(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_font_size_start;
}

// FUNCTION: 0x4846f0
void set_area_ui_object_highlighted_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_font_colour_end.r = red;
	area->highlighted_font_colour_end.g = green;
	area->highlighted_font_colour_end.b = blue;
	area->highlighted_font_colour_end.a = alpha;
	area->highlighted_font_colour_start.r = red;
	area->highlighted_font_colour_start.g = green;
	area->highlighted_font_colour_start.b = blue;
	area->highlighted_font_colour_start.a = alpha;
}

// FUNCTION: 0x484730
void set_area_ui_object_highlighted_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_font_colour_end.r = red;
	area->highlighted_font_colour_end.g = green;
	area->highlighted_font_colour_end.b = blue;
	area->highlighted_font_colour_end.a = alpha;
}

// FUNCTION: 0x484760
void set_area_ui_object_highlighted_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_font_colour_start.r = red;
	area->highlighted_font_colour_start.g = green;
	area->highlighted_font_colour_start.b = blue;
	area->highlighted_font_colour_start.a = alpha;
}

// FUNCTION: 0x484790
RGB_COLOUR get_area_ui_object_highlighted_font_colour(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (area->basic.animating_flag)	/* sic: always true */
		t = get_ui_object_bounded_colour_t_value(obj);
	else
		t = 1.0f;
	red = area->highlighted_font_colour_end.r - area->highlighted_font_colour_start.r;
	green = area->highlighted_font_colour_end.g - area->highlighted_font_colour_start.g;
	blue = area->highlighted_font_colour_end.b - area->highlighted_font_colour_start.b;
	alpha = area->highlighted_font_colour_end.a - area->highlighted_font_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = area->highlighted_font_colour_start.r + red;
	colour.g = area->highlighted_font_colour_start.g + green;
	colour.b = area->highlighted_font_colour_start.b + blue;
	colour.a = area->highlighted_font_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x4848b0
RGB_COLOUR get_area_ui_object_highlighted_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_font_colour_end;
}

// FUNCTION: 0x4848c0
RGB_COLOUR get_area_ui_object_highlighted_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_font_colour_start;
}

// FUNCTION: 0x4848d0
void set_area_ui_object_selected_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.area->selected_font_type = font_type;
}

// FUNCTION: 0x4848e0
int get_area_ui_object_selected_font_type(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_type;
}

// FUNCTION: 0x4848f0
void set_area_ui_object_selected_font_size(UI_OBJECT *obj, float size)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_font_size_end = size;
	area->selected_font_size_start = size;
}

// FUNCTION: 0x484910
float get_area_ui_object_selected_font_size(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;

	if (!area->basic.animating_flag[UI_TIME_POSITION])
		return area->selected_font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (area->selected_font_size_end - area->selected_font_size_start) + area->selected_font_size_start;
}

// FUNCTION: 0x484970
void set_area_ui_object_selected_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.area->selected_font_size_end = size;
}

// FUNCTION: 0x484990
float get_area_ui_object_selected_font_size_end(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_size_end;
}

// FUNCTION: 0x4849a0
void set_area_ui_object_selected_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.area->selected_font_size_start = size;
}

// FUNCTION: 0x4849c0
float get_area_ui_object_selected_font_size_start(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_size_start;
}

// FUNCTION: 0x4849d0
void set_area_ui_object_selected_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_font_colour_end.r = red;
	area->selected_font_colour_end.g = green;
	area->selected_font_colour_end.b = blue;
	area->selected_font_colour_end.a = alpha;
	area->selected_font_colour_start.r = red;
	area->selected_font_colour_start.g = green;
	area->selected_font_colour_start.b = blue;
	area->selected_font_colour_start.a = alpha;
}

// FUNCTION: 0x484a10
void set_area_ui_object_selected_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_font_colour_end.r = red;
	area->selected_font_colour_end.g = green;
	area->selected_font_colour_end.b = blue;
	area->selected_font_colour_end.a = alpha;
}

// FUNCTION: 0x484a40
void set_area_ui_object_selected_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_font_colour_start.r = red;
	area->selected_font_colour_start.g = green;
	area->selected_font_colour_start.b = blue;
	area->selected_font_colour_start.a = alpha;
}

// FUNCTION: 0x484a70
RGB_COLOUR get_area_ui_object_selected_font_colour(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_colour_start;
}

// FUNCTION: 0x484a80
RGB_COLOUR get_area_ui_object_selected_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_colour_end;
}

// FUNCTION: 0x484a90
RGB_COLOUR get_area_ui_object_selected_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->selected_font_colour_start;
}

// FUNCTION: 0x484aa0
void overload_area_ui_object_text_functions(int type)
{
	fn_set_ui_object_text[type] = set_area_ui_object_text;
	fn_get_ui_object_text[type] = get_area_ui_object_text;
	fn_set_ui_object_text_enum[type] = set_area_ui_object_text_enum;
	fn_get_ui_object_text_enum[type] = get_area_ui_object_text_enum;
	fn_set_ui_object_text_render_mode[type] = set_area_ui_object_text_render_mode;
	fn_get_ui_object_text_render_mode[type] = get_area_ui_object_text_render_mode;
	fn_set_ui_object_add_text[type] = set_area_ui_object_add_text;
	fn_set_ui_object_text_justify[type] = set_area_ui_object_text_justify;
	fn_get_ui_object_text_justify[type] = get_area_ui_object_text_justify;
	fn_set_ui_object_text_rotation[type] = set_area_ui_object_text_rotation;
	fn_get_ui_object_text_rotation[type] = get_area_ui_object_text_rotation;
	fn_set_ui_object_text_word_wrap[type] = set_area_ui_object_text_word_wrap;
	fn_get_ui_object_text_word_wrap[type] = get_area_ui_object_text_word_wrap;
	fn_set_ui_object_tab_width[type] = set_area_ui_object_tab_width;
	fn_get_ui_object_tab_width[type] = get_area_ui_object_tab_width;
	fn_set_ui_object_font_type[type] = set_area_ui_object_font_type;
	fn_get_ui_object_font_type[type] = get_area_ui_object_font_type;
	fn_set_ui_object_font_size[type] = set_area_ui_object_font_size;
	fn_get_ui_object_font_size[type] = get_area_ui_object_font_size;
	fn_set_ui_object_font_size_end[type] = set_area_ui_object_font_size_end;
	fn_get_ui_object_font_size_end[type] = get_area_ui_object_font_size_end;
	fn_set_ui_object_font_size_start[type] = set_area_ui_object_font_size_start;
	fn_get_ui_object_font_size_start[type] = get_area_ui_object_font_size_start;
	fn_set_ui_object_font_colour[type] = set_area_ui_object_font_colour;
	fn_set_ui_object_font_colour_end[type] = set_area_ui_object_font_colour_end;
	fn_set_ui_object_font_colour_start[type] = set_area_ui_object_font_colour_start;
	fn_get_ui_object_font_colour[type] = get_area_ui_object_font_colour;
	fn_get_ui_object_font_colour_end[type] = get_area_ui_object_font_colour_end;
	fn_get_ui_object_font_colour_start[type] = get_area_ui_object_font_colour_start;
	fn_set_ui_object_highlighted_font_type[type] = set_area_ui_object_highlighted_font_type;
	fn_get_ui_object_highlighted_font_type[type] = get_area_ui_object_highlighted_font_type;
	fn_set_ui_object_highlighted_font_size[type] = set_area_ui_object_highlighted_font_size;
	fn_get_ui_object_highlighted_font_size[type] = get_area_ui_object_highlighted_font_size;
	fn_set_ui_object_highlighted_font_size_end[type] = set_area_ui_object_highlighted_font_size_end;
	fn_get_ui_object_highlighted_font_size_end[type] = get_area_ui_object_highlighted_font_size_end;
	fn_set_ui_object_highlighted_font_size_start[type] = set_area_ui_object_highlighted_font_size_start;
	fn_get_ui_object_highlighted_font_size_start[type] = get_area_ui_object_highlighted_font_size_start;
	fn_set_ui_object_highlighted_font_colour[type] = set_area_ui_object_highlighted_font_colour;
	fn_set_ui_object_highlighted_font_colour_end[type] = set_area_ui_object_highlighted_font_colour_end;
	fn_set_ui_object_highlighted_font_colour_start[type] = set_area_ui_object_highlighted_font_colour_start;
	fn_get_ui_object_highlighted_font_colour[type] = get_area_ui_object_highlighted_font_colour;
	fn_get_ui_object_highlighted_font_colour_end[type] = get_area_ui_object_highlighted_font_colour_end;
	fn_get_ui_object_highlighted_font_colour_start[type] = get_area_ui_object_highlighted_font_colour_start;
	fn_set_ui_object_selected_font_type[type] = set_area_ui_object_selected_font_type;
	fn_get_ui_object_selected_font_type[type] = get_area_ui_object_selected_font_type;
	fn_set_ui_object_selected_font_size[type] = set_area_ui_object_selected_font_size;
	fn_get_ui_object_selected_font_size[type] = get_area_ui_object_selected_font_size;
	fn_set_ui_object_selected_font_size_end[type] = set_area_ui_object_selected_font_size_end;
	fn_get_ui_object_selected_font_size_end[type] = get_area_ui_object_selected_font_size_end;
	fn_set_ui_object_selected_font_size_start[type] = set_area_ui_object_selected_font_size_start;
	fn_get_ui_object_selected_font_size_start[type] = get_area_ui_object_selected_font_size_start;
	fn_set_ui_object_selected_font_colour[type] = set_area_ui_object_selected_font_colour;
	fn_set_ui_object_selected_font_colour_end[type] = set_area_ui_object_selected_font_colour_end;
	fn_set_ui_object_selected_font_colour_start[type] = set_area_ui_object_selected_font_colour_start;
	fn_get_ui_object_selected_font_colour[type] = get_area_ui_object_selected_font_colour;
	fn_get_ui_object_selected_font_colour_end[type] = get_area_ui_object_selected_font_colour_end;
	fn_get_ui_object_selected_font_colour_start[type] = get_area_ui_object_selected_font_colour_start;
}
