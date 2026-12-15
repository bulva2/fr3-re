/* Object 192: drawing an area: its graphic (stretched, or at its size with offsets and flips) or its background, then
   its text.
   \modules5\ui\ui_obj\area\ar_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>

extern float data_73a470;
extern float data_73a474;
extern float data_73a478;
extern float data_73a47c;
extern void get_ui_object_position_and_size(UI_OBJECT *obj, float *x, float *y, float *x_size, float *y_size);
extern void func_48e670(float *x1, float *y1, float *x2, float *y2);
extern void func_425770(float x1, float y1, float x2, float y2);
extern void *func_47d750(UI_OBJECT *obj);
extern int func_4235d0(void *graphic);
extern void func_423470(void *graphic, int *width, int *height);
extern void func_48f760(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void func_48e450(float x1, float y1, float x2, float y2, UI_OBJECT *obj);
extern int func_48e880(UI_OBJECT *obj, float x1, float y1, float x2, float y2);
extern void set_ui_repaint_area(int x_min, int y_min, int x_max, int y_max);
extern void func_484ec0(UI_OBJECT *obj, int state);

// FUNCTION: 0x483580
void draw_area_ui_object(UI_OBJECT *obj)
{
	float x1;
	float clip_y2;
	float y2;
	float x_size;
	float y_size;
	RGB_COLOUR colour;
	AREA_UI_OBJECT *area;
	float old_viewport_x2;
	float old_viewport_x1 = data_73a470;
	float old_viewport_y2;
	void *graphic;
	float old_viewport_y1 = data_73a474;
	float temp_x1;
	float temp_y1;
	float temp_x2;
	float temp_y2;
	float y1;
	float clip_y1;
	float y_offset;
	float x_offset;
	int old_state;
	float x2;
	float clip_x2;
	int width;
	float clip_x1;
	int height;

	old_viewport_x2 = data_73a478;
	old_viewport_y2 = data_73a47c;
	area = obj->data.area;
	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	x1 = floor(x1);
	y1 = floor(y1);
	x2 = (float)floor(x_size) + x1;
	y2 = (float)floor(y_size) + y1;
	func_48e670(&clip_x1, &clip_y1, &clip_x2, &clip_y2);
	func_425770(clip_x1, clip_y1, clip_x2, clip_y2);
	switch (fn_get_ui_object_graphic_type[obj->type](obj))
	{
		case 1:
			if (fn_get_ui_object_state[obj->type](obj) == 1 && fn_get_ui_object_selected_texture_graphic[obj->type](obj))
				graphic = fn_get_ui_object_selected_texture_graphic[obj->type](obj);
			else if (fn_get_ui_object_highlighted[obj->type](obj) && fn_get_ui_object_highlighted_texture_graphic[obj->type](obj))
				graphic = fn_get_ui_object_highlighted_texture_graphic[obj->type](obj);
			else
				graphic = fn_get_ui_object_texture_graphic[obj->type](obj);
			if (!graphic)
				graphic = func_47d750(obj);
			if (graphic && func_4235d0(graphic))
			{
				colour = fn_get_ui_object_colour[obj->type](obj);
				func_423470(graphic, &width, &height);
				temp_x1 = x1;
				temp_x2 = x2;
				temp_y1 = y1;
				temp_y2 = y2;
				if (!area->stretch_graphic)
				{
					temp_x1 = x1; /* sic: already set */
					temp_x2 = width + x1;
					temp_y1 = y1; /* sic */
					temp_y2 = height + y1;
					x_offset = fn_get_ui_object_x_graphic_offset[obj->type](obj);
					y_offset = fn_get_ui_object_y_graphic_offset[obj->type](obj);
					if (area->x_flip_graphic)
					{
						temp_x1 = x2;
						x_offset *= -1.0;
						temp_x2 = x2 - width;
					}
					if (area->y_flip_graphic)
					{
						temp_y1 = y2;
						y_offset *= -1.0;
						temp_y2 = y2 - height;
					}
					temp_x1 += x_offset * x_size;
					temp_y1 += y_offset * y_size;
					temp_x2 += x_offset * x_size;
					temp_y2 += y_offset * y_size;
				}
				else
				{
					if (area->y_flip_graphic)
					{
						temp_y1 = y2;
						temp_y2 = y1;
					}
					if (area->x_flip_graphic)
					{
						temp_x1 = x2;
						temp_x2 = x1;
					}
				}
				func_48f760(temp_x1, temp_y1, temp_x2, temp_y2, graphic, colour);
			}
			break;
		case 0:
		default:
			if (!fn_get_ui_object_clear[obj->type](obj))
			{
				old_state = fn_get_ui_object_state[obj->type](obj);
				if (!old_state && fn_get_ui_object_highlighted[obj->type](obj))
					fn_set_ui_object_state[obj->type](obj, 2);
				func_48e450(x1, y1, x2, y2, obj);
				fn_set_ui_object_state[obj->type](obj, old_state);
			}
			break;
	}
	if ((fn_get_ui_object_text[obj->type](obj) || fn_get_ui_object_text_enum[obj->type](obj) > 0)
			&& func_48e880(obj, x1, y1, x2, y2))
		set_ui_repaint_area((int)x1, (int)y1, (int)(x2 + 1.0f), (int)(y2 + 1.0f));
	fn_call_ui_object_draw_function[obj->type](obj, 0);
	func_425770(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	func_484ec0(obj, 4);
}

// FUNCTION: 0x483990
void overload_area_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_area_ui_object;
}
