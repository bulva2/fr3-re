/* Object 229: texts' justification offsets.
   \modules5\ui\ui_obj\text\tx_flags.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))

// FUNCTION: 0x48c220
void set_text_ui_object_x_justify_offset(UI_OBJECT *obj, float offset)
{
	FIELD(obj->data, 0x11c, float) = offset;
}

// FUNCTION: 0x48c240
float get_text_ui_object_x_justify_offset(UI_OBJECT *obj)
{
	return FIELD(obj->data, 0x11c, float);
}

// FUNCTION: 0x48c250
void set_text_ui_object_y_justify_offset(UI_OBJECT *obj, float offset)
{
	FIELD(obj->data, 0x120, float) = offset;
}

// FUNCTION: 0x48c270
float get_text_ui_object_y_justify_offset(UI_OBJECT *obj)
{
	return FIELD(obj->data, 0x120, float);
}

// FUNCTION: 0x48c280
void overload_text_ui_object_flag_functions(int type)
{
	fn_set_ui_object_x_justify_offset[type] = set_text_ui_object_x_justify_offset;
	fn_get_ui_object_x_justify_offset[type] = get_text_ui_object_x_justify_offset;
	fn_set_ui_object_y_justify_offset[type] = set_text_ui_object_y_justify_offset;
	fn_get_ui_object_y_justify_offset[type] = get_text_ui_object_y_justify_offset;
}
