/* Object 232: texts' text and fonts.
   \modules5\ui\ui_obj\text\tx_txt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <ui_object.h>

extern MEMORY_POOL ui_memory_pool;

// FUNCTION: 0x48c3d0
void set_text_ui_object_text(UI_OBJECT *obj, wchar_t *text)
{
	TEXT_UI_OBJECT *text_obj = obj->data.text;

	if (text)
	{
		int length = wcslen(text);

		if (text_obj->text)
		{
			if (wcslen(text_obj->text) < length)
			{
				safe_free(ui_memory_pool, text_obj->text);
				text_obj->text = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
			}
		}
		else
			text_obj->text = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
		safe_wcscpy(text_obj->text, length + 1, text);
	}
	else if (text_obj->text)
	{
		if (text_obj->text)	/* sic: tested twice */
			memset(text_obj->text, 0, 4);
	}
}

// FUNCTION: 0x48c490
wchar_t *get_text_ui_object_text(UI_OBJECT *obj)
{
	return obj->data.text->text;
}

// FUNCTION: 0x48c4a0
void set_text_ui_object_text_enum(UI_OBJECT *obj, int text_enum)
{
	obj->data.text->text_enum = text_enum;
}

// FUNCTION: 0x48c4b0
int get_text_ui_object_text_enum(UI_OBJECT *obj)
{
	return obj->data.text->text_enum;
}

// FUNCTION: 0x48c4c0
void set_text_ui_object_text_render_mode(UI_OBJECT *obj, int mode)
{
	obj->data.text->text_render_mode = mode;
}

// FUNCTION: 0x48c4e0
int get_text_ui_object_text_render_mode(UI_OBJECT *obj)
{
	return obj->data.text->text_render_mode;
}

// FUNCTION: 0x48c4f0
void set_text_ui_object_add_text(UI_OBJECT *obj, wchar_t *text)
{
	wchar_t *temp_text;
	int text_length;
	int length;
	TEXT_UI_OBJECT *text_obj = obj->data.text;

	if (!text_obj->text || !wcslen(text_obj->text))
	{
		fn_set_ui_object_text[obj->type](obj, text);
		return;
	}
	length = wcslen(text);
	text_length = wcslen(text_obj->text);
	temp_text = safe_malloc_aligned_memory(ui_memory_pool, (text_length + length) * 2 + 2, 0);
	safe_wcscpy(temp_text, text_length + length + 1, text_obj->text);
	safe_wcscat(temp_text, text_length + length + 1, text);
	fn_set_ui_object_text[obj->type](obj, temp_text);
	safe_free(ui_memory_pool, temp_text);
}

// FUNCTION: 0x48c5b0
void set_text_ui_object_text_justify(UI_OBJECT *obj, int justify)
{
	obj->data.text->text_justify = justify;
}

// FUNCTION: 0x48c5e0
int get_text_ui_object_text_justify(UI_OBJECT *obj)
{
	return obj->data.text->text_justify;
}

// FUNCTION: 0x48c5f0
void set_text_ui_object_text_rotation(UI_OBJECT *obj, float rotation)
{
	obj->data.text->text_rotation = rotation;
}

// FUNCTION: 0x48c610
float get_text_ui_object_text_rotation(UI_OBJECT *obj)
{
	return obj->data.text->text_rotation;
}

// FUNCTION: 0x48c620
void set_text_ui_object_text_word_wrap(UI_OBJECT *obj, int word_wrap)
{
	obj->data.text->text_word_wrap = word_wrap;
}

// FUNCTION: 0x48c650
int get_text_ui_object_text_word_wrap(UI_OBJECT *obj)
{
	return obj->data.text->text_word_wrap;
}

// FUNCTION: 0x48c660
void set_text_ui_object_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.text->font_type = font_type;
}

// FUNCTION: 0x48c670
int get_text_ui_object_font_type(UI_OBJECT *obj)
{
	return obj->data.text->font_type;
}

// FUNCTION: 0x48c680
void set_text_ui_object_tab_width(UI_OBJECT *obj, float tab_width)
{
	obj->data.text->tab_width = tab_width;
}

// FUNCTION: 0x48c6a0
float get_text_ui_object_tab_width(UI_OBJECT *obj)
{
	return obj->data.text->tab_width;
}

// FUNCTION: 0x48c6b0
void set_text_ui_object_font_size(UI_OBJECT *obj, float size)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->font_size_end = size;
	text->font_size_start = size;
}

// FUNCTION: 0x48c6d0
float get_text_ui_object_font_size(UI_OBJECT *obj)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	if (!text->basic.animating_flag[UI_TIME_POSITION])
		return text->font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (text->font_size_end - text->font_size_start) + text->font_size_start;
}

// FUNCTION: 0x48c730
void set_text_ui_object_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.text->font_size_end = size;
}

// FUNCTION: 0x48c750
float get_text_ui_object_font_size_end(UI_OBJECT *obj)
{
	return obj->data.text->font_size_end;
}

// FUNCTION: 0x48c760
void set_text_ui_object_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.text->font_size_start = size;
}

// FUNCTION: 0x48c780
float get_text_ui_object_font_size_start(UI_OBJECT *obj)
{
	return obj->data.text->font_size_start;
}

// FUNCTION: 0x48c790
void set_text_ui_object_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->font_colour_end.r = red;
	text->font_colour_end.g = green;
	text->font_colour_end.b = blue;
	text->font_colour_end.a = alpha;
	text->font_colour_start.r = red;
	text->font_colour_start.g = green;
	text->font_colour_start.b = blue;
	text->font_colour_start.a = alpha;
}

// FUNCTION: 0x48c7d0
void set_text_ui_object_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->font_colour_end.r = red;
	text->font_colour_end.g = green;
	text->font_colour_end.b = blue;
	text->font_colour_end.a = alpha;
}

// FUNCTION: 0x48c800
void set_text_ui_object_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->font_colour_start.r = red;
	text->font_colour_start.g = green;
	text->font_colour_start.b = blue;
	text->font_colour_start.a = alpha;
}

// FUNCTION: 0x48c830
RGB_COLOUR get_text_ui_object_font_colour(UI_OBJECT *obj)
{
	TEXT_UI_OBJECT *text = obj->data.text;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (text->basic.animating_flag)	/* sic: always true */
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = 1.0f;
	red = text->font_colour_end.r - text->font_colour_start.r;
	green = text->font_colour_end.g - text->font_colour_start.g;
	blue = text->font_colour_end.b - text->font_colour_start.b;
	alpha = text->font_colour_end.a - text->font_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = text->font_colour_start.r + red;
	colour.g = text->font_colour_start.g + green;
	colour.b = text->font_colour_start.b + blue;
	colour.a = text->font_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x48c950
RGB_COLOUR get_text_ui_object_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.text->font_colour_end;
}

// FUNCTION: 0x48c960
RGB_COLOUR get_text_ui_object_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.text->font_colour_start;
}

// FUNCTION: 0x48c970
void set_text_ui_object_highlighted_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.text->highlighted_font_type = font_type;
}

// FUNCTION: 0x48c980
int get_text_ui_object_highlighted_font_type(UI_OBJECT *obj)
{
	return obj->data.text->highlighted_font_type;
}

// FUNCTION: 0x48c990
void set_text_ui_object_highlighted_font_size(UI_OBJECT *obj, float size)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->highlighted_font_size_end = size;
	text->highlighted_font_size_start = size;
}

// FUNCTION: 0x48c9b0
float get_text_ui_object_highlighted_font_size(UI_OBJECT *obj)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	if (!text->basic.animating_flag[UI_TIME_POSITION])
		return text->highlighted_font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (text->highlighted_font_size_end - text->highlighted_font_size_start) + text->highlighted_font_size_start;
}

// FUNCTION: 0x48ca10
void set_text_ui_object_highlighted_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.text->highlighted_font_size_end = size;
}

// FUNCTION: 0x48ca30
float get_text_ui_object_highlighted_font_size_end(UI_OBJECT *obj)
{
	return obj->data.text->highlighted_font_size_end;
}

// FUNCTION: 0x48ca40
void set_text_ui_object_highlighted_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.text->highlighted_font_size_start = size;
}

// FUNCTION: 0x48ca60
float get_text_ui_object_highlighted_font_size_start(UI_OBJECT *obj)
{
	return obj->data.text->highlighted_font_size_start;
}

// FUNCTION: 0x48ca70
void set_text_ui_object_highlighted_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->highlighted_font_colour_end.r = red;
	text->highlighted_font_colour_end.g = green;
	text->highlighted_font_colour_end.b = blue;
	text->highlighted_font_colour_end.a = alpha;
	text->highlighted_font_colour_start.r = red;
	text->highlighted_font_colour_start.g = green;
	text->highlighted_font_colour_start.b = blue;
	text->highlighted_font_colour_start.a = alpha;
}

// FUNCTION: 0x48cab0
void set_text_ui_object_highlighted_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->highlighted_font_colour_end.r = red;
	text->highlighted_font_colour_end.g = green;
	text->highlighted_font_colour_end.b = blue;
	text->highlighted_font_colour_end.a = alpha;
}

// FUNCTION: 0x48cae0
void set_text_ui_object_highlighted_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->highlighted_font_colour_start.r = red;
	text->highlighted_font_colour_start.g = green;
	text->highlighted_font_colour_start.b = blue;
	text->highlighted_font_colour_start.a = alpha;
}

// FUNCTION: 0x48cb10
RGB_COLOUR get_text_ui_object_highlighted_font_colour(UI_OBJECT *obj)
{
	TEXT_UI_OBJECT *text = obj->data.text;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (text->basic.animating_flag)	/* sic: always true */
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = 1.0f;
	red = text->highlighted_font_colour_end.r - text->highlighted_font_colour_start.r;
	green = text->highlighted_font_colour_end.g - text->highlighted_font_colour_start.g;
	blue = text->highlighted_font_colour_end.b - text->highlighted_font_colour_start.b;
	alpha = text->highlighted_font_colour_end.a - text->highlighted_font_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = text->highlighted_font_colour_start.r + red;
	colour.g = text->highlighted_font_colour_start.g + green;
	colour.b = text->highlighted_font_colour_start.b + blue;
	colour.a = text->highlighted_font_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x48cc30
RGB_COLOUR get_text_ui_object_highlighted_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.text->highlighted_font_colour_end;
}

// FUNCTION: 0x48cc40
RGB_COLOUR get_text_ui_object_highlighted_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.text->highlighted_font_colour_start;
}

// FUNCTION: 0x48cc50
void set_text_ui_object_selected_font_type(UI_OBJECT *obj, int font_type)
{
	obj->data.text->selected_font_type = font_type;
}

// FUNCTION: 0x48cc60
int get_text_ui_object_selected_font_type(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_type;
}

// FUNCTION: 0x48cc70
void set_text_ui_object_selected_font_size(UI_OBJECT *obj, float size)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->selected_font_size_end = size;
	text->selected_font_size_start = size;
}

// FUNCTION: 0x48cc90
float get_text_ui_object_selected_font_size(UI_OBJECT *obj)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	if (!text->basic.animating_flag[UI_TIME_POSITION])
		return text->selected_font_size_start;
	return fn_get_ui_object_position_t_value[obj->type](obj) * (text->selected_font_size_end - text->selected_font_size_start) + text->selected_font_size_start;
}

// FUNCTION: 0x48ccf0
void set_text_ui_object_selected_font_size_end(UI_OBJECT *obj, float size)
{
	obj->data.text->selected_font_size_end = size;
}

// FUNCTION: 0x48cd10
float get_text_ui_object_selected_font_size_end(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_size_end;
}

// FUNCTION: 0x48cd20
void set_text_ui_object_selected_font_size_start(UI_OBJECT *obj, float size)
{
	obj->data.text->selected_font_size_start = size;
}

// FUNCTION: 0x48cd40
float get_text_ui_object_selected_font_size_start(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_size_start;
}

// FUNCTION: 0x48cd50
void set_text_ui_object_selected_font_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->selected_font_colour_end.r = red;
	text->selected_font_colour_end.g = green;
	text->selected_font_colour_end.b = blue;
	text->selected_font_colour_end.a = alpha;
	text->selected_font_colour_start.r = red;
	text->selected_font_colour_start.g = green;
	text->selected_font_colour_start.b = blue;
	text->selected_font_colour_start.a = alpha;
}

// FUNCTION: 0x48cd90
void set_text_ui_object_selected_font_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->selected_font_colour_end.r = red;
	text->selected_font_colour_end.g = green;
	text->selected_font_colour_end.b = blue;
	text->selected_font_colour_end.a = alpha;
}

// FUNCTION: 0x48cdc0
void set_text_ui_object_selected_font_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	TEXT_UI_OBJECT *text = obj->data.text;

	text->selected_font_colour_start.r = red;
	text->selected_font_colour_start.g = green;
	text->selected_font_colour_start.b = blue;
	text->selected_font_colour_start.a = alpha;
}

// FUNCTION: 0x48cdf0
RGB_COLOUR get_text_ui_object_selected_font_colour(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_colour_start;
}

// FUNCTION: 0x48ce00
RGB_COLOUR get_text_ui_object_selected_font_colour_end(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_colour_end;
}

// FUNCTION: 0x48ce10
RGB_COLOUR get_text_ui_object_selected_font_colour_start(UI_OBJECT *obj)
{
	return obj->data.text->selected_font_colour_start;
}

// FUNCTION: 0x48ce20
void overload_text_ui_object_text_functions(int type)
{
	fn_set_ui_object_text[type] = set_text_ui_object_text;
	fn_get_ui_object_text[type] = get_text_ui_object_text;
	fn_set_ui_object_text_enum[type] = set_text_ui_object_text_enum;
	fn_get_ui_object_text_enum[type] = get_text_ui_object_text_enum;
	fn_set_ui_object_text_render_mode[type] = set_text_ui_object_text_render_mode;
	fn_get_ui_object_text_render_mode[type] = get_text_ui_object_text_render_mode;
	fn_set_ui_object_add_text[type] = set_text_ui_object_add_text;
	fn_set_ui_object_text_justify[type] = set_text_ui_object_text_justify;
	fn_get_ui_object_text_justify[type] = get_text_ui_object_text_justify;
	fn_set_ui_object_text_rotation[type] = set_text_ui_object_text_rotation;
	fn_get_ui_object_text_rotation[type] = get_text_ui_object_text_rotation;
	fn_set_ui_object_text_word_wrap[type] = set_text_ui_object_text_word_wrap;
	fn_get_ui_object_text_word_wrap[type] = get_text_ui_object_text_word_wrap;
	fn_set_ui_object_font_type[type] = set_text_ui_object_font_type;
	fn_get_ui_object_font_type[type] = get_text_ui_object_font_type;
	fn_set_ui_object_font_size[type] = set_text_ui_object_font_size;
	fn_get_ui_object_font_size[type] = get_text_ui_object_font_size;
	fn_set_ui_object_font_size_end[type] = set_text_ui_object_font_size_end;
	fn_get_ui_object_font_size_end[type] = get_text_ui_object_font_size_end;
	fn_set_ui_object_font_size_start[type] = set_text_ui_object_font_size_start;
	fn_get_ui_object_font_size_start[type] = get_text_ui_object_font_size_start;
	fn_set_ui_object_tab_width[type] = set_text_ui_object_tab_width;
	fn_get_ui_object_tab_width[type] = get_text_ui_object_tab_width;
	fn_set_ui_object_font_colour[type] = set_text_ui_object_font_colour;
	fn_set_ui_object_font_colour_end[type] = set_text_ui_object_font_colour_end;
	fn_set_ui_object_font_colour_start[type] = set_text_ui_object_font_colour_start;
	fn_get_ui_object_font_colour[type] = get_text_ui_object_font_colour;
	fn_get_ui_object_font_colour_end[type] = get_text_ui_object_font_colour_end;
	fn_get_ui_object_font_colour_start[type] = get_text_ui_object_font_colour_start;
	fn_set_ui_object_highlighted_font_type[type] = set_text_ui_object_highlighted_font_type;
	fn_get_ui_object_highlighted_font_type[type] = get_text_ui_object_highlighted_font_type;
	fn_set_ui_object_highlighted_font_size[type] = set_text_ui_object_highlighted_font_size;
	fn_get_ui_object_highlighted_font_size[type] = get_text_ui_object_highlighted_font_size;
	fn_set_ui_object_highlighted_font_size_end[type] = set_text_ui_object_highlighted_font_size_end;
	fn_get_ui_object_highlighted_font_size_end[type] = get_text_ui_object_highlighted_font_size_end;
	fn_set_ui_object_highlighted_font_size_start[type] = set_text_ui_object_highlighted_font_size_start;
	fn_get_ui_object_highlighted_font_size_start[type] = get_text_ui_object_highlighted_font_size_start;
	fn_set_ui_object_highlighted_font_colour[type] = set_text_ui_object_highlighted_font_colour;
	fn_set_ui_object_highlighted_font_colour_end[type] = set_text_ui_object_highlighted_font_colour_end;
	fn_set_ui_object_highlighted_font_colour_start[type] = set_text_ui_object_highlighted_font_colour_start;
	fn_get_ui_object_highlighted_font_colour[type] = get_text_ui_object_highlighted_font_colour;
	fn_get_ui_object_highlighted_font_colour_end[type] = get_text_ui_object_highlighted_font_colour_end;
	fn_get_ui_object_highlighted_font_colour_start[type] = get_text_ui_object_highlighted_font_colour_start;
	fn_set_ui_object_selected_font_type[type] = set_text_ui_object_selected_font_type;
	fn_get_ui_object_selected_font_type[type] = get_text_ui_object_selected_font_type;
	fn_set_ui_object_selected_font_size[type] = set_text_ui_object_selected_font_size;
	fn_get_ui_object_selected_font_size[type] = get_text_ui_object_selected_font_size;
	fn_set_ui_object_selected_font_size_end[type] = set_text_ui_object_selected_font_size_end;
	fn_get_ui_object_selected_font_size_end[type] = get_text_ui_object_selected_font_size_end;
	fn_set_ui_object_selected_font_size_start[type] = set_text_ui_object_selected_font_size_start;
	fn_get_ui_object_selected_font_size_start[type] = get_text_ui_object_selected_font_size_start;
	fn_set_ui_object_selected_font_colour[type] = set_text_ui_object_selected_font_colour;
	fn_set_ui_object_selected_font_colour_end[type] = set_text_ui_object_selected_font_colour_end;
	fn_set_ui_object_selected_font_colour_start[type] = set_text_ui_object_selected_font_colour_start;
	fn_get_ui_object_selected_font_colour[type] = get_text_ui_object_selected_font_colour;
	fn_get_ui_object_selected_font_colour_end[type] = get_text_ui_object_selected_font_colour_end;
	fn_get_ui_object_selected_font_colour_start[type] = get_text_ui_object_selected_font_colour_start;
}
