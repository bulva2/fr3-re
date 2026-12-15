/* Object 199: creating and destroying basic objects.
   \modules5\ui\ui_obj\basic\ba_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x485e00
void create_basic_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	BASIC_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(BASIC_UI_OBJECT), 0);
	obj->data.basic = new_object;
	memset(new_object, 0, sizeof(BASIC_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
}

// FUNCTION: 0x485e50
void destroy_basic_ui_object(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	UI_OBJECT *parent = basic->parent;
	UI_OBJECT *pred;
	UI_OBJECT *stack_next;
	UI_OBJECT *succ;
	UI_OBJECT *stack_prev;
	UI_OBJECT *next;
	UI_OBJECT *prev;

	if (parent && parent->data.basic->child == obj)
		if (basic->next)
			parent->data.basic->child = basic->next;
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
	next = basic->next;
	prev = basic->prev;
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
	if (basic->child)
		destroy_ui_object(basic->child);
	if (basic->object_id)
	{
		safe_free(ui_memory_pool, basic->object_id);
		basic->object_id = 0;
	}
	safe_free(ui_memory_pool, obj->data.basic);
	decrease_ui_object_counter();
}

// FUNCTION: 0x485fa0
void overload_basic_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_basic_ui_object;
	fn_destroy_ui_object[type] = destroy_basic_ui_object;
}
