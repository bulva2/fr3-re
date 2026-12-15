/* Object 238: fills in a list object's functions.
   \modules5\ui\ui_obj\list\li_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48dd40
void initialise_list_ui_object_functions(int type)
{
	initialise_area_ui_object_functions(type);
	overload_list_ui_object_create_functions(type);
	overload_list_ui_object_update_functions(type);
	overload_list_ui_object_flag_functions(type);
	overload_list_ui_object_draw_functions(type);
}
