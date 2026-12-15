/* Object 209: copies a graphic's data. Not in FR2 or Total Immersion Racing; the file name follows the other types' and the link
   order. */

#include <string.h>
#include <ui_object.h>

// FUNCTION: 0x48a1b0
void copy_graphic_ui_object(UI_OBJECT *obj, GRAPHIC_UI_OBJECT *new_graphic, UI_OBJECT *source, GRAPHIC_UI_OBJECT *graphic)
{
	void *dst;
	void *src;

	copy_basic_ui_object(obj, &new_graphic->basic, source, &graphic->basic);
	dst = &new_graphic->x_graphic_offset;
	src = &graphic->x_graphic_offset;
	memcpy(dst, src, sizeof(GRAPHIC_UI_OBJECT) - sizeof(BASIC_UI_OBJECT));
}
