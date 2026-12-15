/* Object 180: the default notification (what events the object reacts to) functions.
   \modules5\ui\ui_sys\ui_funcs\ui_notif.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_notify_on[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_notify_on[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted_notify_on[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted_notify_on[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_sound_notify_on[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_sound_notify_on[NUM_UI_TYPES];

// FUNCTION: 0x481000
void default_set_ui_object_notify_on(UI_OBJECT *obj, int type)
{
}

// FUNCTION: 0x481010
int default_get_ui_object_notify_on(UI_OBJECT *obj)
{
	return 2;
}

// FUNCTION: 0x481020
void set_ui_object_notify_on_default_functions(void)
{
	int i;

	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_notify_on[i] = default_set_ui_object_notify_on;
		fn_get_ui_object_notify_on[i] = default_get_ui_object_notify_on;
		fn_set_ui_object_highlighted_notify_on[i] = default_set_ui_object_notify_on;
		fn_get_ui_object_highlighted_notify_on[i] = default_get_ui_object_notify_on;
		fn_set_ui_object_sound_notify_on[i] = default_set_ui_object_notify_on;
		fn_get_ui_object_sound_notify_on[i] = default_get_ui_object_notify_on;
	}
}
