/* Object 210: creating and destroying graphics.
   \modules5\ui\ui_obj\graphic\gr_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48a1e0
void create_graphic_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	GRAPHIC_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(GRAPHIC_UI_OBJECT), 0);
	obj->data.graphic = new_object;
	memset(new_object, 0, sizeof(GRAPHIC_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
}

// FUNCTION: 0x48a230
void destroy_graphic_ui_object(UI_OBJECT *obj)
{
	GRAPHIC_UI_OBJECT *graphic = obj->data.graphic;
	UI_OBJECT *parent = graphic->basic.parent;
	UI_OBJECT *pred;
	UI_OBJECT *stack_next;
	UI_OBJECT *succ;
	UI_OBJECT *stack_prev;
	UI_OBJECT *next;
	UI_OBJECT *prev;

	if (parent && obj == parent->data.basic->child)
		if (graphic->basic.next)
			parent->data.basic->child = graphic->basic.next;
		else
			parent->data.basic->child = 0;
	stack_next = obj->stack_next;
	stack_prev = obj->stack_prev;
	succ = obj->succ;
	pred = obj->pred;
	if (succ)
	{
		if (pred)
		{
			succ->pred = pred;
			pred->succ = succ;
		}
		else
			succ->pred = 0;
	}
	else if (pred)
		pred->succ = 0;
	if (stack_next)
	{
		if (stack_prev)
		{
			stack_next->stack_prev = stack_prev;
			stack_prev->stack_next = stack_next;
		}
		else
			stack_next->stack_prev = 0;
	}
	else if (stack_prev)
		pred->stack_next = 0;	/* sic: stack_prev was meant */
	next = graphic->basic.next;
	prev = graphic->basic.prev;
	if (next)
	{
		if (prev)
		{
			fn_set_ui_object_prev[next->type](next, prev);
			fn_set_ui_object_next[prev->type](prev, next);
		}
		else
			fn_set_ui_object_prev[next->type](next, 0);
	}
	else if (prev)
		fn_set_ui_object_next[prev->type](prev, 0);
	if (graphic->basic.child)
		destroy_ui_object(graphic->basic.child);
	safe_free(ui_memory_pool, obj->data.graphic);
	decrease_ui_object_counter();
}

// FUNCTION: 0x48a350
void overload_graphic_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_graphic_ui_object;
	fn_destroy_ui_object[type] = destroy_graphic_ui_object;
}
