/* Original names and file unknown (names are addresses): draws a graphic at an offset. */

#include <ui_sys.h>

int data_58f398 = 0;
int data_58f39c = 0;
void *data_58f3a0 = 0;

extern RGB_COLOUR default_font_colour;

// FUNCTION: 0x428fc0
void func_428fc0(void *graphic, int x, int y)
{
	data_58f3a0 = graphic;
	data_58f398 = x;
	data_58f39c = y;
}

// FUNCTION: 0x428fe0
void func_428fe0(float screen_x, float screen_y)
{
	float x = screen_x - data_58f398;
	float y = screen_y - data_58f39c;
	int width;
	int height;

	if (!data_58f3a0 || !func_4235d0(data_58f3a0))
		return;
	func_423470(data_58f3a0, &width, &height);
	func_421370(x, y, width + x, height + y, data_58f3a0, default_font_colour);
}

// FUNCTION: 0x429080
int func_429080(void)
{
	if (!data_58f3a0 || !func_4235d0(data_58f3a0))
		return 0;
	return 1;
}
