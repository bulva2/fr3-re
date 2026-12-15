/* Object 193: areas' flags and offsets.
   \modules5\ui\ui_obj\area\ar_flags.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x4839a0
void set_area_ui_object_autosize(UI_OBJECT *obj, int autosize)
{
	obj->data.area->autosize = autosize;
}

// FUNCTION: 0x4839c0
int get_area_ui_object_autosize(UI_OBJECT *obj)
{
	return obj->data.area->autosize;
}

// FUNCTION: 0x4839d0
void set_area_ui_object_x_justify_offset(UI_OBJECT *obj, float offset)
{
	obj->data.area->x_justify_offset = offset;
}

// FUNCTION: 0x4839f0
float get_area_ui_object_x_justify_offset(UI_OBJECT *obj)
{
	return obj->data.area->x_justify_offset;
}

// FUNCTION: 0x483a00
void set_area_ui_object_y_justify_offset(UI_OBJECT *obj, float offset)
{
	obj->data.area->y_justify_offset = offset;
}

// FUNCTION: 0x483a20
float get_area_ui_object_y_justify_offset(UI_OBJECT *obj)
{
	return obj->data.area->y_justify_offset;
}

// FUNCTION: 0x483a30
void set_area_ui_object_x_graphic_offset(UI_OBJECT *obj, float offset)
{
	obj->data.area->x_graphic_offset = offset;
}

// FUNCTION: 0x483a50
float get_area_ui_object_x_graphic_offset(UI_OBJECT *obj)
{
	return obj->data.area->x_graphic_offset;
}

// FUNCTION: 0x483a60
void set_area_ui_object_y_graphic_offset(UI_OBJECT *obj, float offset)
{
	obj->data.area->y_graphic_offset = offset;
}

// FUNCTION: 0x483a80
float get_area_ui_object_y_graphic_offset(UI_OBJECT *obj)
{
	return obj->data.area->y_graphic_offset;
}

// FUNCTION: 0x483a90
void set_area_ui_object_x_flip_graphic(UI_OBJECT *obj, int flip)
{
	obj->data.area->x_flip_graphic = flip;
}

// FUNCTION: 0x483ac0
int get_area_ui_object_x_flip_graphic(UI_OBJECT *obj)
{
	return obj->data.area->x_flip_graphic;
}

// FUNCTION: 0x483ad0
void set_area_ui_object_y_flip_graphic(UI_OBJECT *obj, int flip)
{
	obj->data.area->y_flip_graphic = flip;
}

// FUNCTION: 0x483b00
int get_area_ui_object_y_flip_graphic(UI_OBJECT *obj)
{
	return obj->data.area->y_flip_graphic;
}

// FUNCTION: 0x483b10
void set_area_ui_object_additive_graphic(UI_OBJECT *obj, int additive)
{
	obj->data.area->additive_graphic = additive;
}

// FUNCTION: 0x483b30
int get_area_ui_object_additive_graphic(UI_OBJECT *obj)
{
	return obj->data.area->additive_graphic;
}

// FUNCTION: 0x483b40
void overload_area_ui_object_flag_functions(int type)
{
	fn_set_ui_object_autosize[type] = set_area_ui_object_autosize;
	fn_get_ui_object_autosize[type] = get_area_ui_object_autosize;
	fn_set_ui_object_x_justify_offset[type] = set_area_ui_object_x_justify_offset;
	fn_get_ui_object_x_justify_offset[type] = get_area_ui_object_x_justify_offset;
	fn_set_ui_object_y_justify_offset[type] = set_area_ui_object_y_justify_offset;
	fn_get_ui_object_y_justify_offset[type] = get_area_ui_object_y_justify_offset;
	fn_set_ui_object_x_graphic_offset[type] = set_area_ui_object_x_graphic_offset;
	fn_get_ui_object_x_graphic_offset[type] = get_area_ui_object_x_graphic_offset;
	fn_set_ui_object_y_graphic_offset[type] = set_area_ui_object_y_graphic_offset;
	fn_get_ui_object_y_graphic_offset[type] = get_area_ui_object_y_graphic_offset;
	fn_set_ui_object_x_flip_graphic[type] = set_area_ui_object_x_flip_graphic;
	fn_get_ui_object_x_flip_graphic[type] = get_area_ui_object_x_flip_graphic;
	fn_set_ui_object_y_flip_graphic[type] = set_area_ui_object_y_flip_graphic;
	fn_get_ui_object_y_flip_graphic[type] = get_area_ui_object_y_flip_graphic;
	fn_set_ui_object_additive_graphic[type] = set_area_ui_object_additive_graphic;
	fn_get_ui_object_additive_graphic[type] = get_area_ui_object_additive_graphic;
}
