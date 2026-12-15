/* Object 225: copies a button's data (a button has the same data as an area). Not in FR2 or Total Immersion Racing; the file
   name follows the other types' (text.c holds the text version) and the link order. */

#include <ui_object.h>

// FUNCTION: 0x48bf00
void func_48bf00(UI_OBJECT *obj, void *new_data, int unused, void *old_data)
{
	func_482c00(obj, new_data, unused, old_data);
}
