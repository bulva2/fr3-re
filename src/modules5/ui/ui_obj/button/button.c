/* Object 225: copies a button's data (a button has the same data as an area). Not in FR2 or Total Immersion Racing; the file
   name follows the other types' (text.c holds the text version) and the link order. */

#include <ui_object.h>

// FUNCTION: 0x48bf00
void copy_button_ui_object(UI_OBJECT *obj, AREA_UI_OBJECT *new_area, UI_OBJECT *source, AREA_UI_OBJECT *area)
{
	copy_area_ui_object(obj, new_area, source, area);
}
