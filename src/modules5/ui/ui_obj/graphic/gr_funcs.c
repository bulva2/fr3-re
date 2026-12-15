/* Object 214: fills in a graphic object's functions.
   \modules5\ui\ui_obj\graphic\gr_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48b010
void initialise_graphic_ui_object_functions(int type)
{
	initialise_basic_ui_object_functions(type);
	overload_graphic_ui_object_create_functions(type);
	overload_graphic_ui_object_colour_functions(type);
	overload_graphic_ui_object_draw_functions(type);
	overload_graphic_ui_object_flag_functions(type);
	overload_graphic_ui_object_graphic_functions(type);
}
