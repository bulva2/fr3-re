/* Object 173: repaints the UI and keeps the lists of child objects.
   \modules5\ui\ui_man.c: file name from Total Immersion Racing by link order; names are FR2's. 0x47c840 and
   0x47c850 are not in FR2. */

#include <ui_object.h>

extern float data_73a470;
extern float data_73a474;
extern float data_73a478;
extern float data_73a47c;

extern void func_435ec0(int x);
extern int func_428ec0(void);
extern void func_428fa0(void);
extern void func_4259e0(void);
extern void func_48e730(float *x1, float *y1, float *x2, float *y2);
extern void func_425770(float x1, float y1, float x2, float y2);
extern void func_415b30(int a, int b, int c, int d);
extern void func_48b730(void);
extern void func_48e6d0(float x1, float y1, float x2, float y2);

void (*ui_user_function)(void) = 0;
int exit_ui = 0;
int data_5907fc = 0;
UI_OBJECT *root_object = 0;

// FUNCTION: 0x47c600
void ui_repaint(void)
{
	float old_viewport_x1;
	float old_viewport_y1;
	float old_viewport_x2;
	float old_viewport_y2;

	func_435ec0(0);
	if (func_428ec0())
	{
		float a;
		float c;
		float b;
		float d;

		func_4259e0();
		func_48e730(&a, &b, &c, &d);
		func_425770(a, b, c, d);
		func_428fa0();
	}
	old_viewport_x1 = data_73a470;
	old_viewport_y1 = data_73a474;
	old_viewport_x2 = data_73a478;
	old_viewport_y2 = data_73a47c;
	func_435ec0(0);
	if (func_428ec0())
	{
		func_415b30(0, 0, 0, 0);
		func_48b730();
		func_428fa0();
	}
	func_48e6d0(old_viewport_x1, old_viewport_y1, old_viewport_x2, old_viewport_y2);
	func_435ec0(0);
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

	((BASIC_UI_OBJECT *)obj->data)->parent = 0;
	((BASIC_UI_OBJECT *)obj->data)->prev = 0;
	((BASIC_UI_OBJECT *)obj->data)->next = 0;
	if (prev)
		((BASIC_UI_OBJECT *)prev->data)->next = next;
	else
		((BASIC_UI_OBJECT *)parent->data)->child = next;
	if (next)
		((BASIC_UI_OBJECT *)next->data)->prev = prev;
}

// FUNCTION: 0x47c7c0
void insert_ui_object_into_parents_list(UI_OBJECT *obj, UI_OBJECT *parent, UI_OBJECT *prev)
{
	UI_OBJECT *next;

	((BASIC_UI_OBJECT *)obj->data)->parent = parent;
	if (!prev)
	{
		next = fn_get_ui_object_child[parent->type](parent);
		((BASIC_UI_OBJECT *)parent->data)->child = obj;
		((BASIC_UI_OBJECT *)obj->data)->next = next;
		if (next)
			((BASIC_UI_OBJECT *)next->data)->prev = obj;
	}
	else
	{
		next = fn_get_ui_object_next[prev->type](prev);
		((BASIC_UI_OBJECT *)obj->data)->prev = prev;
		((BASIC_UI_OBJECT *)obj->data)->next = next;
		if (next)
			((BASIC_UI_OBJECT *)next->data)->prev = obj;
		((BASIC_UI_OBJECT *)prev->data)->next = obj;
	}
}

// FUNCTION: 0x47c840
void func_47c840(int x)
{
	data_5907fc = x;
}

// FUNCTION: 0x47c850
int func_47c850(void)
{
	return data_5907fc;
}
