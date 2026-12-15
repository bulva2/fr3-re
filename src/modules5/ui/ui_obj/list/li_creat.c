/* Object 234: creating lists.
   \modules5\ui\ui_obj\list\li_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <fontsys.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48d750
void create_list_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	LIST_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(LIST_UI_OBJECT), 0);
	obj->data.list = new_object;
	memset(new_object, 0, sizeof(LIST_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
	if (new_object->area.font_type == -1)
		new_object->area.font_type = get_font_type();
	if (new_object->area.highlighted_font_type == -1)
		new_object->area.highlighted_font_type = new_object->area.font_type;
	if (new_object->area.selected_font_type == -1)
		new_object->area.selected_font_type = new_object->area.font_type;
}

// FUNCTION: 0x48d7f0
void overload_list_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_list_ui_object;
}
