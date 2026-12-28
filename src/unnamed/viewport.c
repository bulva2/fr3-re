/* Object 69 (file name unknown): the UI viewport that drawing is clipped to, kept as floats and as whole pixels. FR2 has
   ui_set_viewport/ui_get_clip_area with static floats in its UI file; FR3 keeps them in a file of their own. Names ours. */

#include <rgb.h>
#include <fpu.h>
#include <ui_sys.h>
#include <vertex.h>

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

/* Indexed by the sign of a distance to the edge: -1 is outside. */
int left_clip_bit_array[2] = {OUTCODE_XMIN, 0};
int right_clip_bit_array[2] = {OUTCODE_XMAX, 0};
int top_clip_bit_array[2] = {OUTCODE_YMIN, 0};
int bottom_clip_bit_array[2] = {OUTCODE_YMAX, 0};

UI_VIEWPORT ui_viewport;
UI_PIXEL_VIEWPORT ui_pixel_viewport;

// FUNCTION: 0x425740
void get_ui_viewport(UI_VIEWPORT *viewport)
{
	viewport->x1 = ui_viewport.x1;
	viewport->x2 = ui_viewport.x2;
	viewport->y1 = ui_viewport.y1;
	viewport->y2 = ui_viewport.y2;
}

// FUNCTION: 0x425770
void set_ui_viewport(float x1, float y1, float x2, float y2)
{
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x4257d0
void set_ui_master_viewport(float x1, float y1, float x2, float y2)
{
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x425830
void set_ui_viewport_with_offset(float x1, float y1, float x2, float y2, float x_offset, float y_offset)
{
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x425890
void fill_ui_viewport(RGB_COLOUR colour)
{
	fill_rectangle(ui_pixel_viewport.x1, ui_pixel_viewport.y1, ui_pixel_viewport.x2, ui_pixel_viewport.y2, colour);
}

// FUNCTION: 0x4258c0
int get_ui_viewport_outcode(float x, float y)
{
	float right = ui_viewport.x2 - x;
	float left = x - ui_viewport.x1;
	float bottom = ui_viewport.y2 - y;
	float top = y - ui_viewport.y1;
	unsigned int ileft = *(unsigned int *)&left;
	unsigned int itop = *(unsigned int *)&top;
	unsigned int iright = *(unsigned int *)&right;
	unsigned int ibottom = *(unsigned int *)&bottom;

	ileft >>= 31;
	itop = (itop & 0x80000000) >> 30;
	ileft &= 1;
	iright >>= 29;
	ibottom = (ibottom & 0x80000000) >> 28;
	iright &= 4;
	ileft |= itop;
	iright |= ibottom;
	return ileft | iright;
}
