/* Object 224: buttons' connections to the neighbouring buttons.
   \modules5\ui\ui_obj\button\bu_links.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x48bd70
void set_button_ui_object_left_connection(UI_OBJECT *obj, UI_OBJECT *left)
{
	obj->data.button->left_connection = left;
}

// FUNCTION: 0x48bd80
UI_OBJECT *get_button_ui_object_left_connection(UI_OBJECT *obj)
{
	return obj->data.button->left_connection;
}

// FUNCTION: 0x48bd90
void set_button_ui_object_right_connection(UI_OBJECT *obj, UI_OBJECT *right)
{
	obj->data.button->right_connection = right;
}

// FUNCTION: 0x48bda0
UI_OBJECT *get_button_ui_object_right_connection(UI_OBJECT *obj)
{
	return obj->data.button->right_connection;
}

// FUNCTION: 0x48bdb0
void set_button_ui_object_up_connection(UI_OBJECT *obj, UI_OBJECT *up)
{
	obj->data.button->up_connection = up;
}

// FUNCTION: 0x48bdc0
UI_OBJECT *get_button_ui_object_up_connection(UI_OBJECT *obj)
{
	return obj->data.button->up_connection;
}

// FUNCTION: 0x48bdd0
void set_button_ui_object_down_connection(UI_OBJECT *obj, UI_OBJECT *down)
{
	obj->data.button->down_connection = down;
}

// FUNCTION: 0x48bde0
UI_OBJECT *get_button_ui_object_down_connection(UI_OBJECT *obj)
{
	return obj->data.button->down_connection;
}

// FUNCTION: 0x48bdf0
void set_ui_object_horizontal_connection(UI_OBJECT *o1, UI_OBJECT *o2)
{
	fn_set_ui_object_right_connection[o1->type](o1, o2);
	fn_set_ui_object_left_connection[o2->type](o2, o1);
}

// FUNCTION: 0x48be20
void set_ui_object_vertical_connection(UI_OBJECT *o1, UI_OBJECT *o2)
{
	fn_set_ui_object_down_connection[o1->type](o1, o2);
	fn_set_ui_object_up_connection[o2->type](o2, o1);
}

// FUNCTION: 0x48be50
void set_button_ui_object_link_1b4(UI_OBJECT *obj, UI_OBJECT *link)
{
	obj->data.button->link_1b4 = link;
}

// FUNCTION: 0x48be60
UI_OBJECT *get_button_ui_object_link_1b4(UI_OBJECT *obj)
{
	return obj->data.button->link_1b4;
}

// FUNCTION: 0x48be70
void overload_button_ui_object_link_functions(int type)
{
	fn_set_ui_object_left_connection[type] = set_button_ui_object_left_connection;
	fn_get_ui_object_left_connection[type] = get_button_ui_object_left_connection;
	fn_set_ui_object_right_connection[type] = set_button_ui_object_right_connection;
	fn_get_ui_object_right_connection[type] = get_button_ui_object_right_connection;
	fn_set_ui_object_up_connection[type] = set_button_ui_object_up_connection;
	fn_get_ui_object_up_connection[type] = get_button_ui_object_up_connection;
	fn_set_ui_object_down_connection[type] = set_button_ui_object_down_connection;
	fn_get_ui_object_down_connection[type] = get_button_ui_object_down_connection;
	fn_set_ui_object_link_1b4[type] = set_button_ui_object_link_1b4;
	fn_get_ui_object_link_1b4[type] = get_button_ui_object_link_1b4;
}
