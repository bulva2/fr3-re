/* Object 191: areas' colours, each a start and an end colour that the colour time value blends between.
   \modules5\ui\ui_obj\area\ar_col.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

extern float func_485b90(UI_OBJECT *obj, int time_type);

// FUNCTION: 0x482e90
void set_area_ui_object_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->colour_end.r = red;
	area->colour_end.g = green;
	area->colour_end.b = blue;
	area->colour_end.a = alpha;
	area->colour_start.r = red;
	area->colour_start.g = green;
	area->colour_start.b = blue;
	area->colour_start.a = alpha;
}

// FUNCTION: 0x482ed0
void set_area_ui_object_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->colour_end.r = red;
	area->colour_end.g = green;
	area->colour_end.b = blue;
	area->colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x482f10
void set_area_ui_object_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->colour_start.r = red;
	area->colour_start.g = green;
	area->colour_start.b = blue;
	area->colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x482f50
RGB_COLOUR get_area_ui_object_colour(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (area->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = func_485b90(obj, UI_TIME_COLOUR);
	red = area->colour_end.r - area->colour_start.r;
	green = area->colour_end.g - area->colour_start.g;
	blue = area->colour_end.b - area->colour_start.b;
	alpha = area->colour_end.a - area->colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = area->colour_start.r + red;
	colour.g = area->colour_start.g + green;
	colour.b = area->colour_start.b + blue;
	colour.a = area->colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x483070
RGB_COLOUR get_area_ui_object_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->colour_end;
}

// FUNCTION: 0x483080
RGB_COLOUR get_area_ui_object_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->colour_start;
}

// FUNCTION: 0x483090
void set_area_ui_object_highlighted_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_colour_end.r = red;
	area->highlighted_colour_end.g = green;
	area->highlighted_colour_end.b = blue;
	area->highlighted_colour_end.a = alpha;
	area->highlighted_colour_start.r = red;
	area->highlighted_colour_start.g = green;
	area->highlighted_colour_start.b = blue;
	area->highlighted_colour_start.a = alpha;
}

// FUNCTION: 0x4830d0
void set_area_ui_object_highlighted_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_colour_end.r = red;
	area->highlighted_colour_end.g = green;
	area->highlighted_colour_end.b = blue;
	area->highlighted_colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483110
void set_area_ui_object_highlighted_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->highlighted_colour_start.r = red;
	area->highlighted_colour_start.g = green;
	area->highlighted_colour_start.b = blue;
	area->highlighted_colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483150
RGB_COLOUR get_area_ui_object_highlighted_colour(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (area->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = func_485b90(obj, UI_TIME_COLOUR);
	red = area->highlighted_colour_end.r - area->highlighted_colour_start.r;
	green = area->highlighted_colour_end.g - area->highlighted_colour_start.g;
	blue = area->highlighted_colour_end.b - area->highlighted_colour_start.b;
	alpha = area->highlighted_colour_end.a - area->highlighted_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = area->highlighted_colour_start.r + red;
	colour.g = area->highlighted_colour_start.g + green;
	colour.b = area->highlighted_colour_start.b + blue;
	colour.a = area->highlighted_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x483270
RGB_COLOUR get_area_ui_object_highlighted_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_colour_end;
}

// FUNCTION: 0x483280
RGB_COLOUR get_area_ui_object_highlighted_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_colour_start;
}

// FUNCTION: 0x483290
void set_area_ui_object_selected_colour(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_colour_end.r = red;
	area->selected_colour_end.g = green;
	area->selected_colour_end.b = blue;
	area->selected_colour_end.a = alpha;
	area->selected_colour_start.r = red;
	area->selected_colour_start.g = green;
	area->selected_colour_start.b = blue;
	area->selected_colour_start.a = alpha;
}

// FUNCTION: 0x4832d0
void set_area_ui_object_selected_colour_end(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_colour_end.r = red;
	area->selected_colour_end.g = green;
	area->selected_colour_end.b = blue;
	area->selected_colour_end.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483310
void set_area_ui_object_selected_colour_start(UI_OBJECT *obj, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->selected_colour_start.r = red;
	area->selected_colour_start.g = green;
	area->selected_colour_start.b = blue;
	area->selected_colour_start.a = alpha;
	fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483350
RGB_COLOUR get_area_ui_object_selected_colour(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	RGB_COLOUR colour;
	int red;
	int green;
	int blue;
	int alpha;
	float t;

	if (area->basic.animating_flag[UI_TIME_COLOUR])
		t = fn_get_ui_object_colour_t_value[obj->type](obj);
	else
		t = func_485b90(obj, UI_TIME_COLOUR);
	red = area->selected_colour_end.r - area->selected_colour_start.r;
	green = area->selected_colour_end.g - area->selected_colour_start.g;
	blue = area->selected_colour_end.b - area->selected_colour_start.b;
	alpha = area->selected_colour_end.a - area->selected_colour_start.a;
	red = red * t;
	green = green * t;
	blue = blue * t;
	alpha = alpha * t;
	colour.r = area->selected_colour_start.r + red;
	colour.g = area->selected_colour_start.g + green;
	colour.b = area->selected_colour_start.b + blue;
	colour.a = area->selected_colour_start.a + alpha;
	return colour;
}

// FUNCTION: 0x483470
RGB_COLOUR get_area_ui_object_selected_colour_end(UI_OBJECT *obj)
{
	return obj->data.area->selected_colour_end;
}

// FUNCTION: 0x483480
RGB_COLOUR get_area_ui_object_selected_colour_start(UI_OBJECT *obj)
{
	return obj->data.area->selected_colour_start;
}

// FUNCTION: 0x483490
void overload_area_ui_object_colour_functions(int type)
{
	fn_set_ui_object_colour[type] = set_area_ui_object_colour;
	fn_set_ui_object_colour_end[type] = set_area_ui_object_colour_end;
	fn_set_ui_object_colour_start[type] = set_area_ui_object_colour_start;
	fn_set_ui_object_highlighted_colour[type] = set_area_ui_object_highlighted_colour;
	fn_set_ui_object_highlighted_colour_end[type] = set_area_ui_object_highlighted_colour_end;
	fn_set_ui_object_highlighted_colour_start[type] = set_area_ui_object_highlighted_colour_start;
	fn_set_ui_object_selected_colour[type] = set_area_ui_object_selected_colour;
	fn_set_ui_object_selected_colour_end[type] = set_area_ui_object_selected_colour_end;
	fn_set_ui_object_selected_colour_start[type] = set_area_ui_object_selected_colour_start;
	fn_get_ui_object_colour[type] = get_area_ui_object_colour;
	fn_get_ui_object_colour_end[type] = get_area_ui_object_colour_end;
	fn_get_ui_object_colour_start[type] = get_area_ui_object_colour_start;
	fn_get_ui_object_highlighted_colour[type] = get_area_ui_object_highlighted_colour;
	fn_get_ui_object_highlighted_colour_end[type] = get_area_ui_object_highlighted_colour_end;
	fn_get_ui_object_highlighted_colour_start[type] = get_area_ui_object_highlighted_colour_start;
	fn_get_ui_object_selected_colour[type] = get_area_ui_object_selected_colour;
	fn_get_ui_object_selected_colour_end[type] = get_area_ui_object_selected_colour_end;
	fn_get_ui_object_selected_colour_start[type] = get_area_ui_object_selected_colour_start;
}
