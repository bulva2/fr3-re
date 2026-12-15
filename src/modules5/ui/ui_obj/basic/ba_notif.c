/* Object 205: what basic objects' functions and sound effects are called on.
   \modules5\ui\ui_obj\basic\ba_notif.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

// FUNCTION: 0x487210
void set_basic_ui_object_notify_on(UI_OBJECT *obj, int notify_on)
{
	obj->data.basic->notify_on = notify_on;
}

// FUNCTION: 0x487240
int get_basic_ui_object_notify_on(UI_OBJECT *obj)
{
	return obj->data.basic->notify_on;
}

// FUNCTION: 0x487250
void set_basic_ui_object_highlighted_notify_on(UI_OBJECT *obj, int highlighted_notify_on)
{
	obj->data.basic->highlighted_notify_on = highlighted_notify_on;
}

// FUNCTION: 0x487280
int get_basic_ui_object_highlighted_notify_on(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted_notify_on;
}

// FUNCTION: 0x487290
void set_basic_ui_object_sound_notify_on(UI_OBJECT *obj, int sound_notify_on)
{
	obj->data.basic->sound_notify_on = sound_notify_on;
}

// FUNCTION: 0x4872c0
int get_basic_ui_object_sound_notify_on(UI_OBJECT *obj)
{
	return obj->data.basic->sound_notify_on;
}

// FUNCTION: 0x4872d0
void overload_basic_ui_object_notify_functions(int type)
{
	fn_set_ui_object_notify_on[type] = set_basic_ui_object_notify_on;
	fn_get_ui_object_notify_on[type] = get_basic_ui_object_notify_on;
	fn_set_ui_object_highlighted_notify_on[type] = set_basic_ui_object_highlighted_notify_on;
	fn_get_ui_object_highlighted_notify_on[type] = get_basic_ui_object_highlighted_notify_on;
	fn_set_ui_object_sound_notify_on[type] = set_basic_ui_object_sound_notify_on;
	fn_get_ui_object_sound_notify_on[type] = get_basic_ui_object_sound_notify_on;
}
