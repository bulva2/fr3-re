/* Object 211: graphics' colours, each a start and an end colour that the colour time value blends between.
   \modules5\ui\ui_obj\graphic\gr_col.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48a370
void set_graphic_ui_object_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->colour_end.r = red;
	graphic->colour_end.g = green;
	graphic->colour_end.b = blue;
	graphic->colour_end.a = alpha;
	graphic->colour_start.r = red;
	graphic->colour_start.g = green;
	graphic->colour_start.b = blue;
	graphic->colour_start.a = alpha;
}

// FUNCTION: 0x48a3b0
void set_graphic_ui_object_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->colour_end.r = red;
	graphic->colour_end.g = green;
	graphic->colour_end.b = blue;
	graphic->colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a3f0
void set_graphic_ui_object_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->colour_start.r = red;
	graphic->colour_start.g = green;
	graphic->colour_start.b = blue;
	graphic->colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a430
RGB_COLOUR get_graphic_ui_object_colour(UI_OBJECT *obj)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (graphic->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = get_ui_object_end_t_value(obj, UI_TIME_COLOUR);
	red = graphic->colour_end.r - graphic->colour_start.r;
	green = graphic->colour_end.g - graphic->colour_start.g;
	blue = graphic->colour_end.b - graphic->colour_start.b;
	alpha = graphic->colour_end.a - graphic->colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = graphic->colour_start.r + red;
	colour.g = graphic->colour_start.g + green;
	colour.b = graphic->colour_start.b + blue;
	colour.a = graphic->colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x48a550
RGB_COLOUR get_graphic_ui_object_colour_end(UI_OBJECT *obj)
{
	return obj->data.graphic->colour_end;
}

// FUNCTION: 0x48a560
RGB_COLOUR get_graphic_ui_object_colour_start(UI_OBJECT *obj)
{
	return obj->data.graphic->colour_start;
}

// FUNCTION: 0x48a570
void set_graphic_ui_object_highlighted_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->highlighted_colour_end.r = red;
	graphic->highlighted_colour_end.g = green;
	graphic->highlighted_colour_end.b = blue;
	graphic->highlighted_colour_end.a = alpha;
	graphic->highlighted_colour_start.r = red;
	graphic->highlighted_colour_start.g = green;
	graphic->highlighted_colour_start.b = blue;
	graphic->highlighted_colour_start.a = alpha;
}

// FUNCTION: 0x48a5b0
void set_graphic_ui_object_highlighted_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->highlighted_colour_end.r = red;
	graphic->highlighted_colour_end.g = green;
	graphic->highlighted_colour_end.b = blue;
	graphic->highlighted_colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a5f0
void set_graphic_ui_object_highlighted_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->highlighted_colour_start.r = red;
	graphic->highlighted_colour_start.g = green;
	graphic->highlighted_colour_start.b = blue;
	graphic->highlighted_colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a630
RGB_COLOUR get_graphic_ui_object_highlighted_colour(UI_OBJECT *obj)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (graphic->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = get_ui_object_end_t_value(obj, UI_TIME_COLOUR);
	red = graphic->highlighted_colour_end.r - graphic->highlighted_colour_start.r;
	green = graphic->highlighted_colour_end.g - graphic->highlighted_colour_start.g;
	blue = graphic->highlighted_colour_end.b - graphic->highlighted_colour_start.b;
	alpha = graphic->highlighted_colour_end.a - graphic->highlighted_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = graphic->highlighted_colour_start.r + red;
	colour.g = graphic->highlighted_colour_start.g + green;
	colour.b = graphic->highlighted_colour_start.b + blue;
	colour.a = graphic->highlighted_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x48a750
RGB_COLOUR get_graphic_ui_object_highlighted_colour_end(UI_OBJECT *obj)
{
	return obj->data.graphic->highlighted_colour_end;
}

// FUNCTION: 0x48a760
RGB_COLOUR get_graphic_ui_object_highlighted_colour_start(UI_OBJECT *obj)
{
	return obj->data.graphic->highlighted_colour_start;
}

// FUNCTION: 0x48a770
void set_graphic_ui_object_selected_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->selected_colour_end.r = red;
	graphic->selected_colour_end.g = green;
	graphic->selected_colour_end.b = blue;
	graphic->selected_colour_end.a = alpha;
	graphic->selected_colour_start.r = red;
	graphic->selected_colour_start.g = green;
	graphic->selected_colour_start.b = blue;
	graphic->selected_colour_start.a = alpha;
}

// FUNCTION: 0x48a7b0
void set_graphic_ui_object_selected_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->selected_colour_end.r = red;
	graphic->selected_colour_end.g = green;
	graphic->selected_colour_end.b = blue;
	graphic->selected_colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a7f0
void set_graphic_ui_object_selected_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->selected_colour_start.r = red;
	graphic->selected_colour_start.g = green;
	graphic->selected_colour_start.b = blue;
	graphic->selected_colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x48a830
RGB_COLOUR get_graphic_ui_object_selected_colour(UI_OBJECT *obj)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (graphic->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = get_ui_object_end_t_value(obj, UI_TIME_COLOUR);
	red = graphic->selected_colour_end.r - graphic->selected_colour_start.r;
	green = graphic->selected_colour_end.g - graphic->selected_colour_start.g;
	blue = graphic->selected_colour_end.b - graphic->selected_colour_start.b;
	alpha = graphic->selected_colour_end.a - graphic->selected_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = graphic->selected_colour_start.r + red;
	colour.g = graphic->selected_colour_start.g + green;
	colour.b = graphic->selected_colour_start.b + blue;
	colour.a = graphic->selected_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x48a950
RGB_COLOUR get_graphic_ui_object_selected_colour_end(UI_OBJECT *obj)
{
	return obj->data.graphic->selected_colour_end;
}

// FUNCTION: 0x48a960
RGB_COLOUR get_graphic_ui_object_selected_colour_start(UI_OBJECT *obj)
{
	return obj->data.graphic->selected_colour_start;
}

// FUNCTION: 0x48a970
void overload_graphic_ui_object_colour_functions(int type)
{
	fn_set_ui_object_colour[type] = set_graphic_ui_object_colour;
	fn_set_ui_object_colour_end[type] = set_graphic_ui_object_colour_end;
	fn_set_ui_object_colour_start[type] = set_graphic_ui_object_colour_start;
	fn_set_ui_object_highlighted_colour[type] = set_graphic_ui_object_highlighted_colour;
	fn_set_ui_object_highlighted_colour_end[type] = set_graphic_ui_object_highlighted_colour_end;
	fn_set_ui_object_highlighted_colour_start[type] = set_graphic_ui_object_highlighted_colour_start;
	fn_set_ui_object_selected_colour[type] = set_graphic_ui_object_selected_colour;
	fn_set_ui_object_selected_colour_end[type] = set_graphic_ui_object_selected_colour_end;
	fn_set_ui_object_selected_colour_start[type] = set_graphic_ui_object_selected_colour_start;
	fn_get_ui_object_colour[type] = get_graphic_ui_object_colour;
	fn_get_ui_object_colour_end[type] = get_graphic_ui_object_colour_end;
	fn_get_ui_object_colour_start[type] = get_graphic_ui_object_colour_start;
	fn_get_ui_object_highlighted_colour[type] = get_graphic_ui_object_highlighted_colour;
	fn_get_ui_object_highlighted_colour_end[type] = get_graphic_ui_object_highlighted_colour_end;
	fn_get_ui_object_highlighted_colour_start[type] = get_graphic_ui_object_highlighted_colour_start;
	fn_get_ui_object_selected_colour[type] = get_graphic_ui_object_selected_colour;
	fn_get_ui_object_selected_colour_end[type] = get_graphic_ui_object_selected_colour_end;
	fn_get_ui_object_selected_colour_start[type] = get_graphic_ui_object_selected_colour_start;
}
