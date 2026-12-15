/* Object 227: creating texts.
   \modules5\ui\ui_obj\text\tx_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <fontsys.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48c050
void create_text_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	TEXT_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(TEXT_UI_OBJECT), 0);
	obj->data.text = new_object;
	memset(new_object, 0, sizeof(TEXT_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
	if (new_object->font_type == -1)
		new_object->font_type = get_font_type();
	if (new_object->highlighted_font_type == -1)
		new_object->highlighted_font_type = new_object->font_type;
	if (new_object->selected_font_type == -1)
		new_object->selected_font_type = new_object->font_type;
}

// FUNCTION: 0x48c0f0
void overload_text_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_text_ui_object;
}
