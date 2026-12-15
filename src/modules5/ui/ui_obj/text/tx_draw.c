/* Object 228: drawing a text.
   \modules5\ui\ui_obj\text\tx_draw.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48c100
void draw_text_ui_object(UI_OBJECT *obj)
{
	float x1;
	float x2;
	float y1;
	float y2;
	float x_size;
	float y_size;

	get_ui_object_position_and_size(obj, &x1, &y1, &x_size, &y_size);
	x1 = floor(x1);
	y1 = floor(y1);
	x2 = (float)floor(x_size) + x1;
	y2 = (float)floor(y_size) + y1;
	if ((fn_get_ui_object_text[obj->type](obj) || fn_get_ui_object_text_enum[obj->type](obj) > 0)
			&& ui_draw_text(obj, x1, y1, x2, y2))
		set_ui_repaint_area((int)x1, (int)y1, (int)(x2 + 1.0f), (int)(y2 + 1.0f));
	update_ui_object_sound_effect(obj, 4);
}

// FUNCTION: 0x48c210
void overload_text_ui_object_draw_functions(int type)
{
	fn_draw_ui_object[type] = draw_text_ui_object;
}
