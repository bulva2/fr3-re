/* Object 231: fills in a text object's functions.
   \modules5\ui\ui_obj\text\tx_funcs.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48c3a0
void initialise_text_ui_object_functions(int type)
{
	initialise_basic_ui_object_functions(type);
	overload_text_ui_object_create_functions(type);
	overload_text_ui_object_flag_functions(type);
	overload_text_ui_object_function_functions(type);
	overload_text_ui_object_text_functions(type);
	overload_text_ui_object_draw_functions(type);
}
