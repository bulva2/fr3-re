/* Object 190: creating and destroying areas.
   \modules5\ui\ui_obj\area\ar_creat.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <string.h>
#include <safemem.h>
#include <ui_object.h>

extern MEMORY_POOL ui_memory_pool;
extern void copy_ui_defaults(int type, UI_OBJECT *obj);
extern void set_ui_object_attributes(UI_OBJECT *obj, void *pargs);

// FUNCTION: 0x482c80
void create_area_ui_object(UI_OBJECT *obj, int type, void *pargs)
{
	AREA_UI_OBJECT *new_object;

	increase_ui_object_counter();
	obj->type = type;
	new_object = safe_malloc_aligned_memory(ui_memory_pool, sizeof(AREA_UI_OBJECT), 0);
	obj->data.area = new_object;
	memset(new_object, 0, sizeof(AREA_UI_OBJECT));
	copy_ui_defaults(type, obj);
	set_ui_object_attributes(obj, pargs);
	if (new_object->font_type == -1)
		new_object->font_type = get_font_type();
	if (new_object->highlighted_font_type == -1)
		new_object->highlighted_font_type = new_object->font_type;
	if (new_object->selected_font_type == -1)
		new_object->selected_font_type = new_object->font_type;
}

// FUNCTION: 0x482d20
void destroy_area_ui_object(UI_OBJECT *obj)
{
	AREA_UI_OBJECT *area = obj->data.area;
	UI_OBJECT *parent = area->basic.parent;
	UI_OBJECT *stack_prev;
	UI_OBJECT *prev;
	UI_OBJECT *pred;
	UI_OBJECT *stack_next;
	UI_OBJECT *next;
	UI_OBJECT *succ;

	if (parent && obj == parent->data.basic->child)
		if (area->basic.next)
			parent->data.basic->child = area->basic.next;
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
	next = obj->data.basic->next;
	prev = obj->data.basic->prev;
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
	if (obj->data.basic->child)
		destroy_ui_object(obj->data.basic->child);
	if (area->text)
		safe_free(ui_memory_pool, area->text);
	safe_free(ui_memory_pool, obj->data.area);
	decrease_ui_object_counter();
}

// FUNCTION: 0x482e70
void overload_area_ui_object_create_functions(int type)
{
	fn_create_ui_object[type] = create_area_ui_object;
	fn_destroy_ui_object[type] = destroy_area_ui_object;
}
