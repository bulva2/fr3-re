/* Original names and file unknown (names are addresses): draws a graphic at an offset. */

#include <ui_sys.h>
#include <colour.h>

int mouse_pointer_graphic_x = 0;
int mouse_pointer_graphic_y = 0;
void *mouse_pointer_graphic = 0;


// FUNCTION: 0x428fc0
void set_mouse_pointer_graphic(void *graphic, int x, int y)
{
	mouse_pointer_graphic = graphic;
	mouse_pointer_graphic_x = x;
	mouse_pointer_graphic_y = y;
}

// FUNCTION: 0x428fe0
void draw_mouse_pointer_graphic(float screen_x, float screen_y)
{
	float x = screen_x - mouse_pointer_graphic_x;
	float y = screen_y - mouse_pointer_graphic_y;
	int width;
	int height;

	if (!mouse_pointer_graphic || !is_texture_graphic_currently_loaded(mouse_pointer_graphic))
		return;
	get_texture_graphic_source_dimensions(mouse_pointer_graphic, &width, &height);
	draw_texture_graphic(x, y, width + x, height + y, mouse_pointer_graphic, sys_col_white);
}

// FUNCTION: 0x429080
int get_mouse_pointer_graphic_loaded(void)
{
	if (!mouse_pointer_graphic || !is_texture_graphic_currently_loaded(mouse_pointer_graphic))
		return 0;
	return 1;
}
