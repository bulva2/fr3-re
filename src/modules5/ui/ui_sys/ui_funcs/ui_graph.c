/* Object 186: the default functions for graphics.
   \modules5\ui\ui_sys\ui_funcs\ui_graph.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_additive_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_additive_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_texture_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_texture_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_texture_graphic_enum[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_texture_graphic_enum[NUM_UI_TYPES];
SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_highlighted_texture_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_highlighted_texture_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_GRAPHIC_FUNCTION fn_set_ui_object_selected_texture_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_GRAPHIC_FUNCTION fn_get_ui_object_selected_texture_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_graphic_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_graphic_type[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_stretch_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_stretch_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_end[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_start[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_end[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_start[NUM_UI_TYPES];

// FUNCTION: 0x481f70
void default_set_ui_object_texture_graphic(UI_OBJECT *obj, void *graphic)
{
}

// FUNCTION: 0x481f80
void *default_get_ui_object_texture_graphic(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481f90
void default_set_ui_object_texture_graphic_enum(UI_OBJECT *obj, int texture_graphic_enum)
{
}

// FUNCTION: 0x481fa0
int default_get_ui_object_texture_graphic_enum(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481fb0
void default_set_ui_object_graphic_type(UI_OBJECT *obj, int graphic_type)
{
}

// FUNCTION: 0x481fc0
int default_get_ui_object_graphic_type(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481fd0
void default_set_ui_object_graphic_file(UI_OBJECT *obj, void *file)
{
}

// FUNCTION: 0x481fe0
void *default_get_ui_object_graphic_file(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481ff0
void default_set_ui_object_blur(UI_OBJECT *obj, float blur)
{
}

// FUNCTION: 0x482000
float default_get_ui_object_blur(UI_OBJECT *obj)
{
	return 0.0f;
}

// FUNCTION: 0x482010
void set_ui_object_graphic_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_additive_graphic[i] = default_set_ui_object_graphic_type;
		fn_get_ui_object_additive_graphic[i] = default_get_ui_object_graphic_type;
		fn_set_ui_object_texture_graphic[i] = default_set_ui_object_texture_graphic;
		fn_get_ui_object_texture_graphic[i] = default_get_ui_object_texture_graphic;
		fn_set_ui_object_texture_graphic_enum[i] = default_set_ui_object_texture_graphic_enum;
		fn_get_ui_object_texture_graphic_enum[i] = default_get_ui_object_texture_graphic_enum;
		fn_set_ui_object_highlighted_texture_graphic[i] = default_set_ui_object_texture_graphic;
		fn_get_ui_object_highlighted_texture_graphic[i] = default_get_ui_object_texture_graphic;
		fn_set_ui_object_selected_texture_graphic[i] = default_set_ui_object_texture_graphic;
		fn_get_ui_object_selected_texture_graphic[i] = default_get_ui_object_texture_graphic;
		fn_set_ui_object_graphic_type[i] = default_set_ui_object_graphic_type;
		fn_get_ui_object_graphic_type[i] = default_get_ui_object_graphic_type;
		fn_set_ui_object_stretch_graphic[i] = default_set_ui_object_graphic_type;
		fn_get_ui_object_stretch_graphic[i] = default_get_ui_object_graphic_type;
		fn_set_ui_object_blur[i] = default_set_ui_object_blur;
		fn_set_ui_object_blur_end[i] = default_set_ui_object_blur;
		fn_set_ui_object_blur_start[i] = default_set_ui_object_blur;
		fn_get_ui_object_blur[i] = default_get_ui_object_blur;
		fn_get_ui_object_blur_end[i] = default_get_ui_object_blur;
		fn_get_ui_object_blur_start[i] = default_get_ui_object_blur;
	}
}
