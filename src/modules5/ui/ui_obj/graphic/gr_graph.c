/* Object 215: graphics' textures, graphic type and stretching.
   \modules5\ui\ui_obj\graphic\gr_graph.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

extern int func_4235d0(void *graphic);
extern void autosize_object(UI_OBJECT *obj);
extern void *func_47d750(UI_OBJECT *obj);

// FUNCTION: 0x48b040
void set_graphic_ui_object_texture_graphic(UI_OBJECT *obj, void *text_graphic)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;

	graphic->texture_graphic = text_graphic;
	if (text_graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
	if (text_graphic && func_4235d0(text_graphic) && graphic->autosize)
		autosize_object(obj);
}

// FUNCTION: 0x48b0a0
void *get_graphic_ui_object_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->texture_graphic;
}

// FUNCTION: 0x48b0b0
void set_graphic_ui_object_texture_graphic_enum(UI_OBJECT *obj, int graphic_enum)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;
	void *text_graphic;

	graphic->texture_graphic_enum = graphic_enum;
	text_graphic = func_47d750(obj);
	if (text_graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
	if (text_graphic && func_4235d0(text_graphic) && graphic->autosize)
		autosize_object(obj);
}

// FUNCTION: 0x48b120
int get_graphic_ui_object_texture_graphic_enum(UI_OBJECT *obj)
{
	return obj->data.graphic->texture_graphic_enum;
}

// FUNCTION: 0x48b130
void set_graphic_ui_object_highlighted_texture_graphic(UI_OBJECT *obj, void *text_graphic)
{
	obj->data.graphic->highlighted_texture_graphic = text_graphic;
	if (text_graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
}

// FUNCTION: 0x48b160
void *get_graphic_ui_object_highlighted_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->highlighted_texture_graphic;
}

// FUNCTION: 0x48b170
void set_graphic_ui_object_selected_texture_graphic(UI_OBJECT *obj, void *text_graphic)
{
	obj->data.graphic->selected_texture_graphic = text_graphic;
	if (text_graphic)
		fn_set_ui_object_graphic_type[obj->type](obj, 1);
	else
		fn_set_ui_object_graphic_type[obj->type](obj, 0);
}

// FUNCTION: 0x48b1a0
void *get_graphic_ui_object_selected_texture_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->selected_texture_graphic;
}

// FUNCTION: 0x48b1b0
void set_graphic_ui_object_graphic_type(UI_OBJECT *obj, int graphic_type)
{
	obj->data.graphic->graphic_type = graphic_type;
}

// FUNCTION: 0x48b1e0
int get_graphic_ui_object_graphic_type(UI_OBJECT *obj)
{
	return obj->data.graphic->graphic_type;
}

// FUNCTION: 0x48b1f0
void set_graphic_ui_object_stretch_graphic(UI_OBJECT *obj, int stretch)
{
	obj->data.graphic->stretch_graphic = stretch;
}

// FUNCTION: 0x48b210
int get_graphic_ui_object_stretch_graphic(UI_OBJECT *obj)
{
	return obj->data.graphic->stretch_graphic;
}

// FUNCTION: 0x48b220
void overload_graphic_ui_object_graphic_functions(int type)
{
	fn_set_ui_object_texture_graphic[type] = set_graphic_ui_object_texture_graphic;
	fn_get_ui_object_texture_graphic[type] = get_graphic_ui_object_texture_graphic;
	fn_set_ui_object_texture_graphic_enum[type] = set_graphic_ui_object_texture_graphic_enum;
	fn_get_ui_object_texture_graphic_enum[type] = get_graphic_ui_object_texture_graphic_enum;
	fn_set_ui_object_highlighted_texture_graphic[type] = set_graphic_ui_object_highlighted_texture_graphic;
	fn_get_ui_object_highlighted_texture_graphic[type] = get_graphic_ui_object_highlighted_texture_graphic;
	fn_set_ui_object_selected_texture_graphic[type] = set_graphic_ui_object_selected_texture_graphic;
	fn_get_ui_object_selected_texture_graphic[type] = get_graphic_ui_object_selected_texture_graphic;
	fn_set_ui_object_graphic_type[type] = set_graphic_ui_object_graphic_type;
	fn_get_ui_object_graphic_type[type] = get_graphic_ui_object_graphic_type;
	fn_set_ui_object_stretch_graphic[type] = set_graphic_ui_object_stretch_graphic;
	fn_get_ui_object_stretch_graphic[type] = get_graphic_ui_object_stretch_graphic;
}
