/* Original names and file unknown (names are addresses): draws a graphic at an offset. */

#include <ui_sys.h>
#include <colour.h>

int data_58f398 = 0;
int data_58f39c = 0;
void *data_58f3a0 = 0;


// FUNCTION: 0x428fc0
void set_mouse_pointer_graphic(void *graphic, int x, int y)
{
	data_58f3a0 = graphic;
	data_58f398 = x;
	data_58f39c = y;
}

// FUNCTION: 0x428fe0
void draw_mouse_pointer_graphic(float screen_x, float screen_y)
{
	float x = screen_x - data_58f398;
	float y = screen_y - data_58f39c;
	int width;
	int height;

	if (!data_58f3a0 || !is_texture_graphic_currently_loaded(data_58f3a0))
		return;
	get_texture_graphic_source_dimensions(data_58f3a0, &width, &height);
	draw_texture_graphic(x, y, width + x, height + y, data_58f3a0, sys_col_white);
}

// FUNCTION: 0x429080
int get_mouse_pointer_graphic_loaded(void)
{
	if (!data_58f3a0 || !is_texture_graphic_currently_loaded(data_58f3a0))
		return 0;
	return 1;
}
