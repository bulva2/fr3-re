/* Object 173: repaints the UI and keeps the lists of child objects.
   \modules5\ui\ui_man.c: file name from Total Immersion Racing by link order; names are FR2's. 0x47c840 and
   0x47c850 are not in FR2. */

#include <ui_object.h>
#include <ui_sys.h>
#include <3denvset.h>

extern int begin_2d_rendering(void);
extern void end_2d_rendering(void);
extern void clear_depth_buffer(void);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);

void (*ui_user_function)(void) = 0;
int exit_ui = 0;
int ui_draw_functions_disabled = 0;
UI_OBJECT *root_object = 0;

// FUNCTION: 0x47c600
void ui_repaint(void)
{
	float old_viewport_x1;
	float old_viewport_y1;
	float old_viewport_x2;
	float old_viewport_y2;

	set_3d_active_environment(0);
	if (begin_2d_rendering())
	{
		float a;
		float c;
		float b;
		float d;

		clear_depth_buffer();
		ui_get_master_viewport(&a, &b, &c, &d);
		set_ui_viewport(a, b, c, d);
		end_2d_rendering();
	}
	old_viewport_x1 = ui_viewport.x1;
	old_viewport_y1 = ui_viewport.y1;
	old_viewport_x2 = ui_viewport.x2;
	old_viewport_y2 = ui_viewport.y2;
	set_3d_active_environment(0);
	if (begin_2d_rendering())
	{
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
		update_ui_screen_stack();
		end_2d_rendering();
	}
	ui_set_viewport(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	set_3d_active_environment(0);
	if (ui_user_function)
		ui_user_function();
}

// FUNCTION: 0x47c6d0
void ui_set_root_object(UI_OBJECT *new_root)
{
	root_object = new_root;
}

// FUNCTION: 0x47c6e0
UI_OBJECT *ui_get_root_object(void)
{
	return root_object;
}

// FUNCTION: 0x47c6f0
void set_exit_ui(int flag)
{
	exit_ui = flag;
}

// FUNCTION: 0x47c700
void ui_set_user_function(void (*fn)(void))
{
	ui_user_function = fn;
}

// FUNCTION: 0x47c710
void delete_ui_object_from_parents_list(UI_OBJECT *obj)
{
	UI_OBJECT *parent = fn_get_ui_object_parent[obj->type](obj);
	UI_OBJECT *prev = fn_get_ui_object_prev[obj->type](obj);
	UI_OBJECT *next = fn_get_ui_object_next[obj->type](obj);

	obj->data.basic->parent = 0;
	obj->data.basic->prev = 0;
	obj->data.basic->next = 0;
	if (prev)
		prev->data.basic->next = next;
	else
		parent->data.basic->child = next;
	if (next)
		next->data.basic->prev = prev;
}

// FUNCTION: 0x47c7c0
void insert_ui_object_into_parents_list(UI_OBJECT *obj, UI_OBJECT *parent, UI_OBJECT *prev)
{
	UI_OBJECT *next;

	obj->data.basic->parent = parent;
	if (!prev)
	{
		next = fn_get_ui_object_child[parent->type](parent);
		parent->data.basic->child = obj;
		obj->data.basic->next = next;
		if (next)
			next->data.basic->prev = obj;
	}
	else
	{
		next = fn_get_ui_object_next[prev->type](prev);
		obj->data.basic->prev = prev;
		obj->data.basic->next = next;
		if (next)
			next->data.basic->prev = obj;
		prev->data.basic->next = obj;
	}
}

// FUNCTION: 0x47c840
void set_ui_draw_functions_disabled(int x)
{
	ui_draw_functions_disabled = x;
}

// FUNCTION: 0x47c850
int get_ui_draw_functions_disabled(void)
{
	return ui_draw_functions_disabled;
}
