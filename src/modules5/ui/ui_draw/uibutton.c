/* Object 240: draws a button's background, clipped to the viewport.
   \modules5\ui\ui_draw\uibutton.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <fpu.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48e2f0
void ui_draw_button(float x1, float y1, float x2, float y2, int state, UI_OBJECT *obj)
{
	float new_x1;
	float new_y1;
	float new_x2;
	float new_y2;
	int int_x1;
	int int_y1;
	int int_x2;
	int int_y2;
	RGB_COLOUR background_colour;

	new_x1 = x1;
	new_y1 = y1;
	new_x2 = x2;
	new_y2 = y2;
	ui_clip_area(&new_x1, &new_y1, &new_x2, &new_y2);
	if (new_x2 - new_x1 < 2.0f || new_y2 - new_y1 <= 2.0f)
		return;
	float_to_int(new_x1, &int_x1);
	float_to_int(new_y1, &int_y1);
	float_to_int(new_x2, &int_x2);
	float_to_int(new_y2, &int_y2);
	switch (state)
	{
		case UI_OBJECT_STATE_OFF:
			background_colour = fn_get_ui_object_colour[obj->type](obj);
			break;
		case UI_OBJECT_STATE_ON:
			background_colour = fn_get_ui_object_colour[obj->type](obj);
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			background_colour = fn_get_ui_object_highlighted_colour[obj->type](obj);
			break;
	}

	if (x1 != new_x1)
	{
		if (y1 != new_y1)
			fill_rectangle(int_x1, int_y1, int_x2, int_y2, background_colour);
		else
			fill_rectangle(int_x1, int_y1 + 1, int_x2, int_y2, background_colour);
	}
	else if (y1 != new_y1)
		fill_rectangle(int_x1 + 1, int_y1, int_x2, int_y2, background_colour);
	else
		fill_rectangle(int_x1 + 1, int_y1 + 1, int_x2 - 1, int_y2 - 1, background_colour);
}
