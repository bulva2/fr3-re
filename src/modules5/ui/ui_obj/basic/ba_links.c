/* Object 204: basic objects' links: association, parent, child, next and previous.
   \modules5\ui\ui_obj\basic\ba_links.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

void set_basic_ui_object_child(UI_OBJECT *obj, UI_OBJECT *child);

// FUNCTION: 0x486f60
void set_basic_ui_object_association(UI_OBJECT *obj, UI_OBJECT *association)
{
	obj->data.basic->association = association;
}

// FUNCTION: 0x486f70
UI_OBJECT *get_basic_ui_object_association(UI_OBJECT *obj)
{
	return obj->data.basic->association;
}

// FUNCTION: 0x486f80
void set_basic_ui_object_parent(UI_OBJECT *obj, UI_OBJECT *parent)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;
	UI_OBJECT *parent2;
	UI_OBJECT *next;
	UI_OBJECT *prev;

	parent2 = fn_get_ui_object_parent[obj->type](obj);
	if (parent2)
	{
		next = fn_get_ui_object_next[obj->type](obj);
		prev = fn_get_ui_object_prev[obj->type](obj);
		if (next)
			fn_set_ui_object_prev[next->type](next, prev);
		if (prev)
			fn_set_ui_object_next[prev->type](prev, next);
		fn_set_ui_object_next[obj->type](obj, 0);
		fn_set_ui_object_prev[obj->type](obj, 0);
		if (fn_get_ui_object_child[parent2->type](parent2) == obj)
			fn_set_ui_object_child[parent2->type](parent2, next);
	}
	if (parent)
	{
		next = fn_get_ui_object_child[parent->type](parent);
		prev = next;
		if (basic->next)
		{
			fn_set_ui_object_prev[obj->type](obj, 0);
			basic->parent = parent;
			fn_set_ui_object_child[parent->type](parent, obj);
			if (next)
				fn_set_ui_object_prev[next->type](next, obj);
		}
		else
		{
			if (next)
			{
				while (fn_get_ui_object_next[prev->type](prev))
					prev = fn_get_ui_object_next[prev->type](prev);

				fn_set_ui_object_prev[obj->type](obj, prev);
				fn_set_ui_object_next[prev->type](prev, obj);
				basic->parent = parent;
			}
			else
			{
				basic->parent = parent;
				set_basic_ui_object_child(parent, obj);
			}
		}
	}
}

// FUNCTION: 0x487110
UI_OBJECT *get_basic_ui_object_parent(UI_OBJECT *obj)
{
	return obj->data.basic->parent;
}

// FUNCTION: 0x487120
void set_basic_ui_object_child(UI_OBJECT *obj, UI_OBJECT *child)
{
	obj->data.basic->child = child;
}

// FUNCTION: 0x487130
UI_OBJECT *get_basic_ui_object_child(UI_OBJECT *obj)
{
	return obj->data.basic->child;
}

// FUNCTION: 0x487140
void set_basic_ui_object_next(UI_OBJECT *obj, UI_OBJECT *next)
{
	obj->data.basic->next = next;
}

// FUNCTION: 0x487150
UI_OBJECT *get_basic_ui_object_next(UI_OBJECT *obj)
{
	return obj->data.basic->next;
}

// FUNCTION: 0x487160
void set_basic_ui_object_prev(UI_OBJECT *obj, UI_OBJECT *prev)
{
	obj->data.basic->prev = prev;
}

// FUNCTION: 0x487170
UI_OBJECT *get_basic_ui_object_prev(UI_OBJECT *obj)
{
	return obj->data.basic->prev;
}

// FUNCTION: 0x487180
void overload_basic_ui_object_link_functions(int type)
{
	fn_set_ui_object_association[type] = set_basic_ui_object_association;
	fn_get_ui_object_association[type] = get_basic_ui_object_association;
	fn_set_ui_object_parent[type] = set_basic_ui_object_parent;
	fn_get_ui_object_parent[type] = get_basic_ui_object_parent;
	fn_set_ui_object_child[type] = set_basic_ui_object_child;
	fn_get_ui_object_child[type] = get_basic_ui_object_child;
	fn_set_ui_object_next[type] = set_basic_ui_object_next;
	fn_get_ui_object_next[type] = get_basic_ui_object_next;
	fn_set_ui_object_prev[type] = set_basic_ui_object_prev;
	fn_get_ui_object_prev[type] = get_basic_ui_object_prev;
}
