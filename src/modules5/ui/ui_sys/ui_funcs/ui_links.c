/* Object 183: the default functions for links to other objects. The last pair is not in FR2;
   its name is ours (a button keeps the link at +0x1b4, the UI scripts set it with attribute 85).
   \modules5\ui\ui_sys\ui_funcs\ui_links.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_association[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_association[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_parent[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_parent[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_child[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_child[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_next[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_next[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_prev[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_prev[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_left_connection[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_left_connection[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_right_connection[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_right_connection[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_up_connection[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_up_connection[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_down_connection[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_down_connection[NUM_UI_TYPES];
SET_UI_OBJECT_LINK_FUNCTION fn_set_ui_object_link_1b4[NUM_UI_TYPES];
GET_UI_OBJECT_LINK_FUNCTION fn_get_ui_object_link_1b4[NUM_UI_TYPES];

// FUNCTION: 0x481a80
void default_set_ui_object_link(UI_OBJECT *obj, UI_OBJECT *obj2)
{
}

// FUNCTION: 0x481a90
UI_OBJECT *default_get_ui_object_link(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481aa0
void set_ui_object_links_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_association[i] = default_set_ui_object_link;
		fn_get_ui_object_association[i] = default_get_ui_object_link;
		fn_set_ui_object_parent[i] = default_set_ui_object_link;
		fn_get_ui_object_parent[i] = default_get_ui_object_link;
		fn_set_ui_object_child[i] = default_set_ui_object_link;
		fn_get_ui_object_child[i] = default_get_ui_object_link;
		fn_set_ui_object_next[i] = default_set_ui_object_link;
		fn_get_ui_object_next[i] = default_get_ui_object_link;
		fn_set_ui_object_prev[i] = default_set_ui_object_link;
		fn_get_ui_object_prev[i] = default_get_ui_object_link;
		fn_set_ui_object_left_connection[i] = default_set_ui_object_link;
		fn_get_ui_object_left_connection[i] = default_get_ui_object_link;
		fn_set_ui_object_right_connection[i] = default_set_ui_object_link;
		fn_get_ui_object_right_connection[i] = default_get_ui_object_link;
		fn_set_ui_object_up_connection[i] = default_set_ui_object_link;
		fn_get_ui_object_up_connection[i] = default_get_ui_object_link;
		fn_set_ui_object_down_connection[i] = default_set_ui_object_link;
		fn_get_ui_object_down_connection[i] = default_get_ui_object_link;
		fn_set_ui_object_link_1b4[i] = default_set_ui_object_link;
		fn_get_ui_object_link_1b4[i] = default_get_ui_object_link;
	}
}
