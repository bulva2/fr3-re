/* Object 223: fills in a button object's functions.
   \modules5\ui\ui_obj\button\bu_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48bd50
void initialise_button_ui_object_functions(int type)
{
	initialise_area_ui_object_functions(type);
	overload_button_ui_object_create_functions(type);
	overload_button_ui_object_draw_functions(type);
	overload_button_ui_object_link_functions(type);
}
