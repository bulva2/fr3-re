/* Object 217: creating screens.
   \modules5\ui\ui_obj\screen\sc_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <ui_object.h>
#include <ui_sys.h>

int data_590918 = 0;

// FUNCTION: 0x48b6a0
void create_screen_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	SCREEN_UI_OBJECT *new_screen;

	increase_ui_object_counter();
	obj->type = type;
	new_screen = safe_malloc_aligned_memory(ui_memory_pool, sizeof(SCREEN_UI_OBJECT), 0);
	obj->data.screen = new_screen;
	memset(new_screen, 0, sizeof(SCREEN_UI_OBJECT));
	copy_ui_defaults(type, obj);
	new_screen->screen_id = data_590918;
	set_ui_object_attributes(obj, pargs);
}

// FUNCTION: 0x48b700
void overload_screen_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_screen_ui_object;
}
