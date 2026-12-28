/* Object 241: draws an area's background, clipped to the viewport.
   \modules5\ui\ui_draw\uiarea.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48e450
void ui_draw_area(float x1, float y1, float x2, float y2, UI_OBJECT *obj)
{
	int state;
	int int_x1;
	int int_y1;
	int int_x2;
	int int_y2;
	RGB_COLOUR background_colour;

	state = fn_get_ui_object_state[obj->type](obj);
	ui_clip_area(&x1, &y1, &x2, &y2);
	int_x1 = x1;
	int_y1 = y1;
	int_x2 = x2;
	int_y2 = y2;
	switch (state)
	{
		case UI_OBJECT_STATE_HIGHLIGHTED:
			background_colour = fn_get_ui_object_highlighted_colour[obj->type](obj);
			break;
		case UI_OBJECT_STATE_OFF:
		case UI_OBJECT_STATE_ON:
			background_colour = fn_get_ui_object_colour[obj->type](obj);
			break;
	}

	fill_rectangle(int_x1, int_y1, int_x2, int_y2, background_colour);
}
