/* Object 237: lists' row spacing.
   \modules5\ui\ui_obj\list\li_flags.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))

// FUNCTION: 0x48dcf0
void set_list_ui_list_box_y_space(UI_OBJECT *obj, float y_space)
{
	FIELD(obj->data, 0x1a4, float) = y_space;
}

// FUNCTION: 0x48dd10
float get_list_ui_list_box_y_space(UI_OBJECT *obj)
{
	return FIELD(obj->data, 0x1a4, float);
}

// FUNCTION: 0x48dd20
void overload_list_ui_object_flag_functions(int type)
{
	fn_set_ui_object_list_box_y_space[type] = set_list_ui_list_box_y_space;
	fn_get_ui_object_list_box_y_space[type] = get_list_ui_list_box_y_space;
}
