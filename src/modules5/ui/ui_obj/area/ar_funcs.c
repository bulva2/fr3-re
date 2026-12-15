/* Object 195: fills in a area object's functions.
   \modules5\ui\ui_obj\area\ar_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x483c20
void initialise_area_ui_object_functions(int type)
{
	initialise_basic_ui_object_functions(type);
	overload_area_ui_object_create_functions(type);
	overload_area_ui_object_colour_functions(type);
	overload_area_ui_object_draw_functions(type);
	overload_area_ui_object_flag_functions(type);
	overload_area_ui_object_graphic_functions(type);
	overload_area_ui_object_function_functions(type);
	overload_area_ui_object_text_functions(type);
}
