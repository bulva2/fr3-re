/* Object 218: screens draw nothing themselves.
   \modules5\ui\ui_obj\screen\sc_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48b710
void draw_screen_ui_object(UI_OBJECT *obj)
{
}

// FUNCTION: 0x48b720
void overload_screen_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_screen_ui_object;
}
