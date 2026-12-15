/* Object 178: the default draw function.
   \modules5\ui\ui_sys\ui_funcs\ui_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

UI_OBJECT_FUNCTION fn_draw_ui_object[NUM_UI_TYPES];

// FUNCTION: 0x480f40
void default_draw_ui_object(UI_OBJECT *obj)
{
}

// FUNCTION: 0x480f50
void set_ui_object_draw_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
		fn_draw_ui_object[i] = default_draw_ui_object;
}
