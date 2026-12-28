/* Object 219: updating and drawing the stack of screens, from the bottom up.
   \modules5\ui\ui_obj\screen\sc_updt.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x48b730
void update_ui_screen_stack(void)
{
	float x1;
	float y1;
	float x2;
	UI_OBJECT *this_screen;

	this_screen = get_ui_screen_stack_tail();

	while (this_screen)
	{
		SCREEN_UI_OBJECT *screen = this_screen->data.screen;
		if (screen->area.basic.drawable)
		{
			update_basic_colour_time_value(this_screen);
			update_basic_position_time_value(this_screen);
			update_basic_size_time_value(this_screen);
			update_ui_object_sound_effect(this_screen, 6);
			update_precalculated_values(this_screen);
			fn_draw_ui_object[this_screen->type](this_screen);
			if (screen->area.basic.child)
			{
				x1 = fn_get_ui_object_x[this_screen->type](this_screen);
				y1 = fn_get_ui_object_y[this_screen->type](this_screen);
				x2 = x1 + fn_get_ui_object_x_size[this_screen->type](this_screen);
				set_ui_viewport(x1, y1, x2, fn_get_ui_object_y_size[this_screen->type](this_screen) + y1);
				fn_update_ui_object[screen->area.basic.child->type](screen->area.basic.child);
			}
			if (screen->area.basic.next)
				fn_update_ui_object[screen->area.basic.next->type](screen->area.basic.next);
		}
		this_screen = this_screen->stack_prev;
	}
}
