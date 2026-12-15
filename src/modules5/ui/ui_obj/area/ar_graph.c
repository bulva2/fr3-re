/* Object 196: areas' graphics, graphic type, stretching and FR3's blur.
   \modules5\ui\ui_obj\area\ar_graph.c: file name from Total Immersion Racing by link order; names are FR2's (blur: ours). */

#include <ui_object.h>

extern int func_4235d0(void *graphic);
extern void func_482a90(UI_OBJECT *obj);
extern void *func_47d750(UI_OBJECT *obj, int graphic_enum);

// FUNCTION: 0x483c60
void set_area_ui_object_texture_graphic(UI_OBJECT *obj, void *graphic)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->texture_graphic = graphic;
	if (graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
	if (graphic && func_4235d0(graphic) && area->autosize)
		func_482a90(obj);
}

// FUNCTION: 0x483cc0
void *get_area_ui_object_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.area->texture_graphic;
}

// FUNCTION: 0x483cd0
void set_area_ui_object_texture_graphic_enum(UI_OBJECT *obj, int graphic_enum)
{
	AREA_UI_OBJECT *area = obj->data.area;
	void *graphic;

	area->texture_graphic_enum = graphic_enum;
	graphic = func_47d750(obj, graphic_enum);
	if (graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
	if (graphic && func_4235d0(graphic) && area->autosize)
		func_482a90(obj);
}

// FUNCTION: 0x483d40
int get_area_ui_object_texture_graphic_enum(UI_OBJECT *obj)
{
	return obj->data.area->texture_graphic_enum;
}

// FUNCTION: 0x483d50
void set_area_ui_object_highlighted_texture_graphic(UI_OBJECT *obj, void *graphic)
{
	obj->data.area->highlighted_texture_graphic = graphic;
	if (graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
}

// FUNCTION: 0x483d80
void *get_area_ui_object_highlighted_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.area->highlighted_texture_graphic;
}

// FUNCTION: 0x483d90
void set_area_ui_object_selected_texture_graphic(UI_OBJECT *obj, void *graphic)
{
	obj->data.area->selected_texture_graphic = graphic;
	if (graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
}

// FUNCTION: 0x483dc0
void *get_area_ui_object_selected_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.area->selected_texture_graphic;
}

// FUNCTION: 0x483dd0
void set_area_ui_object_graphic_type(UI_OBJECT *obj, int graphic_type)
{
	obj->data.area->graphic_type = graphic_type;
}

// FUNCTION: 0x483e00
int get_area_ui_object_graphic_type(UI_OBJECT *obj)
{
	return obj->data.area->graphic_type;
}

// FUNCTION: 0x483e10
void set_area_ui_object_stretch_graphic(UI_OBJECT *obj, int stretch)
{
	obj->data.area->stretch_graphic = stretch;
}

// FUNCTION: 0x483e40
int get_area_ui_object_stretch_graphic(UI_OBJECT *obj)
{
	return obj->data.area->stretch_graphic;
}

// FUNCTION: 0x483e50
void set_area_ui_object_blur(UI_OBJECT *obj, float blur)
{
	AREA_UI_OBJECT *area = obj->data.area;

	area->blur_end = blur;
	area->blur_start = blur;
}

// FUNCTION: 0x483e70
void set_area_ui_object_blur_end(UI_OBJECT *obj, float blur)
{
	obj->data.area->blur_end = blur;
	fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483ea0
void set_area_ui_object_blur_start(UI_OBJECT *obj, float blur)
{
	obj->data.area->blur_start = blur;
	fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
}

// FUNCTION: 0x483ed0
float get_area_ui_object_blur(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	float t;

	if (!area->basic.animating_flag[UI_TIME_BLUR])
		return area->blur_end;
	t = fn_get_ui_object_blur_t_value[obj->type](obj);
	return (area->blur_end - area->blur_start) * t + area->blur_start;
}

// FUNCTION: 0x483f30
float get_area_ui_object_blur_end(UI_OBJECT *obj)
{
	return obj->data.area->blur_end;
}

// FUNCTION: 0x483f40
float get_area_ui_object_blur_start(UI_OBJECT *obj)
{
	return obj->data.area->blur_start;
}

// FUNCTION: 0x483f50
void overload_area_ui_object_graphic_functions(int type)
{
	fn_set_ui_object_texture_graphic[type] = set_area_ui_object_texture_graphic;
	fn_get_ui_object_texture_graphic[type] = get_area_ui_object_texture_graphic;
	fn_set_ui_object_texture_graphic_enum[type] = set_area_ui_object_texture_graphic_enum;
	fn_get_ui_object_texture_graphic_enum[type] = get_area_ui_object_texture_graphic_enum;
	fn_set_ui_object_highlighted_texture_graphic[type] = set_area_ui_object_highlighted_texture_graphic;
	fn_get_ui_object_highlighted_texture_graphic[type] = get_area_ui_object_highlighted_texture_graphic;
	fn_set_ui_object_selected_texture_graphic[type] = set_area_ui_object_selected_texture_graphic;
	fn_get_ui_object_selected_texture_graphic[type] = get_area_ui_object_selected_texture_graphic;
	fn_set_ui_object_graphic_type[type] = set_area_ui_object_graphic_type;
	fn_get_ui_object_graphic_type[type] = get_area_ui_object_graphic_type;
	fn_set_ui_object_stretch_graphic[type] = set_area_ui_object_stretch_graphic;
	fn_get_ui_object_stretch_graphic[type] = get_area_ui_object_stretch_graphic;
	fn_set_ui_object_blur[type] = set_area_ui_object_blur;
	fn_set_ui_object_blur_end[type] = set_area_ui_object_blur_end;
	fn_set_ui_object_blur_start[type] = set_area_ui_object_blur_start;
	fn_get_ui_object_blur[type] = get_area_ui_object_blur;
	fn_get_ui_object_blur_end[type] = get_area_ui_object_blur_end;
	fn_get_ui_object_blur_start[type] = get_area_ui_object_blur_start;
}
