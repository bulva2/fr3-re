/* Object 177: creating and destroying UI objects of any type.
   \modules5\ui\ui_sys\ui_funcs\ui_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <stdarg.h>
#include <ui_object.h>
#include <ui_sys.h>

CREATE_UI_OBJECT_FUNCTION fn_create_ui_object[NUM_UI_TYPES];
UI_OBJECT_FUNCTION fn_destroy_ui_object[NUM_UI_TYPES];

// FUNCTION: 0x480e80
void default_create_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	obj->type = type;
}

// FUNCTION: 0x480e90
UI_OBJECT *create_ui_object(int type, ...)
{
	UI_OBJECT *obj = get_free_ui_object();
	va_list args;

	if (obj)
	{
		va_start(args, type);
		fn_create_ui_object[type](obj, type, &args);
		va_end(args);
	}
	return obj;
}

// FUNCTION: 0x480ee0
void default_destroy_ui_object(UI_OBJECT *obj)
{
}

// FUNCTION: 0x480ef0
void destroy_ui_object(UI_OBJECT *obj)
{
	fn_destroy_ui_object[obj->type](obj);
	set_free_ui_object(obj);
}

// FUNCTION: 0x480f10
void set_ui_object_create_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_create_ui_object[i] = default_create_ui_object;
		fn_destroy_ui_object[i] = default_destroy_ui_object;
	}
}
