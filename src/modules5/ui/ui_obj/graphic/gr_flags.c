/* Object 213: graphics' flags and offsets.
   \modules5\ui\ui_obj\graphic\gr_flags.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48ae70
void set_graphic_ui_object_autosize(UI_OBJECT *obj, int autosize)
{
	obj->data.graphic->autosize = autosize;
}

// FUNCTION: 0x48ae90
int get_graphic_ui_object_autosize(UI_OBJECT *obj)
{
	return obj->data.graphic->autosize;
}

// FUNCTION: 0x48aea0
void set_graphic_ui_object_x_graphic_offset(UI_OBJECT *obj, float offset)
{
	obj->data.graphic->x_graphic_offset = offset;
}

// FUNCTION: 0x48aec0
float get_graphic_ui_object_x_graphic_offset(UI_OBJECT *obj)
{
	return obj->data.graphic->x_graphic_offset;
}

// FUNCTION: 0x48aed0
void set_graphic_ui_object_y_graphic_offset(UI_OBJECT *obj, float offset)
{
	obj->data.graphic->y_graphic_offset = offset;
}

// FUNCTION: 0x48aef0
float get_graphic_ui_object_y_graphic_offset(UI_OBJECT *obj)
{
	return obj->data.graphic->y_graphic_offset;
}

// FUNCTION: 0x48af00
void set_graphic_ui_object_x_flip_graphic(UI_OBJECT *obj, int flip)
{
	obj->data.graphic->x_flip_graphic = flip;
}

// FUNCTION: 0x48af30
int get_graphic_ui_object_x_flip_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->x_flip_graphic;
}

// FUNCTION: 0x48af40
void set_graphic_ui_object_y_flip_graphic(UI_OBJECT *obj, int flip)
{
	obj->data.graphic->y_flip_graphic = flip;
}

// FUNCTION: 0x48af70
int get_graphic_ui_object_y_flip_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->y_flip_graphic;
}

// FUNCTION: 0x48af80
void overload_graphic_ui_object_flag_functions(int type)
{
	fn_set_ui_object_autosize[type] = set_graphic_ui_object_autosize;
	fn_get_ui_object_autosize[type] = get_graphic_ui_object_autosize;
	fn_set_ui_object_x_graphic_offset[type] = set_graphic_ui_object_x_graphic_offset;
	fn_get_ui_object_x_graphic_offset[type] = get_graphic_ui_object_x_graphic_offset;
	fn_set_ui_object_y_graphic_offset[type] = set_graphic_ui_object_y_graphic_offset;
	fn_get_ui_object_y_graphic_offset[type] = get_graphic_ui_object_y_graphic_offset;
	fn_set_ui_object_x_flip_graphic[type] = set_graphic_ui_object_x_flip_graphic;
	fn_get_ui_object_x_flip_graphic[type] = get_graphic_ui_object_x_flip_graphic;
	fn_set_ui_object_y_flip_graphic[type] = set_graphic_ui_object_y_flip_graphic;
	fn_get_ui_object_y_flip_graphic[type] = get_graphic_ui_object_y_flip_graphic;
}
