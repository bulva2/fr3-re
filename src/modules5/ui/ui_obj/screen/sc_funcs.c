/* Object 220: fills in a screen object's functions.
   \modules5\ui\ui_obj\screen\sc_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48b830
void initialise_screen_ui_object_functions(int type)
{
	initialise_area_ui_object_functions(type);
	overload_screen_ui_object_create_functions(type);
}
