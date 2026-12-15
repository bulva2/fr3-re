/* Object 185: the default update function.
   \modules5\ui\ui_sys\ui_funcs\ui_updt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

UI_OBJECT_FUNCTION fn_update_ui_object[NUM_UI_TYPES];

// FUNCTION: 0x481f40
void default_update_ui_object(UI_OBJECT *obj)
{
}

// FUNCTION: 0x481f50
void set_ui_object_update_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
		fn_update_ui_object[i] = default_update_ui_object;
}
