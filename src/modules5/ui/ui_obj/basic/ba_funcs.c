/* Object 203: fills in a basic object's functions.
   \modules5\ui\ui_obj\basic\ba_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x486f10
void initialise_basic_ui_object_functions(int type)
{
	overload_basic_ui_object_create_functions(type);
	overload_basic_ui_object_draw_functions(type);
	overload_basic_ui_object_flag_functions(type);
	overload_basic_ui_object_function_functions(type);
	overload_basic_ui_object_link_functions(type);
	overload_basic_ui_object_notify_functions(type);
	overload_basic_ui_object_position_functions(type);
	overload_basic_ui_object_update_functions(type);
	overload_basic_ui_object_size_functions(type);
}
