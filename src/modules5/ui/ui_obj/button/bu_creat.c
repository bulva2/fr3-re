/* Object 221: creating buttons.
   \modules5\ui\ui_obj\button\bu_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <fontsys.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48b850
void create_button_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	BUTTON_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(BUTTON_UI_OBJECT), 0);
	obj->data.button = new_object;
	memset(new_object, 0, sizeof(BUTTON_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
	if (new_object->area.font_type == -1)
		new_object->area.font_type = get_font_type();
	if (new_object->area.highlighted_font_type == -1)
		new_object->area.highlighted_font_type = new_object->area.font_type;
	if (new_object->area.selected_font_type == -1)
		new_object->area.selected_font_type = new_object->area.font_type;
}

// FUNCTION: 0x48b8f0
void overload_button_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_button_ui_object;
}
