/* Object 242: clipping the UI's drawing to a viewport.
   \modules5\ui\ui_draw\uiclip.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <math.h>
#include <screen.h>
#include <ui_object.h>
#include <ui_sys.h>

static float master_ui_viewport_x1;
static float master_ui_viewport_x2;
static float master_ui_viewport_y1;
static float master_ui_viewport_y2;
static float ui_viewport_x1;
static float ui_viewport_x2;
static float ui_viewport_y1;
static float ui_viewport_y2;

// FUNCTION: 0x48e510
int ui_clip_area(float *x_min, float *y_min, float *x_max, float *y_max)
{
	int clipped_flag = 0;
	float screen_min_x = 0.0f;
	float screen_min_y = 0.0f;
	float screen_max_x = get_screen_width(get_active_screen());
	float screen_max_y = get_screen_height(get_active_screen());

	if (*x_min < ui_viewport_x1)
	{
		clipped_flag = 1;
		*x_min = ui_viewport_x1;
	}
	if (*x_min < screen_min_x)
	{
		clipped_flag = 1;
		*x_min = screen_min_x;
	}
	if (*x_max < *x_min)
	{
		clipped_flag = 1;
		*x_max = *x_min;
	}
	if (*x_max > ui_viewport_x2)
	{
		clipped_flag = 1;
		*x_max = ui_viewport_x2;
	}
	if (*x_max > screen_max_x)
	{
		clipped_flag = 1;
		*x_max = screen_max_x;
	}
	if (*x_min > *x_max)
	{
		clipped_flag = 1;
		*x_min = *x_max;
	}
	if (*y_min < ui_viewport_y1)
	{
		clipped_flag = 1;
		*y_min = ui_viewport_y1;
	}
	if (*y_min < screen_min_y)
	{
		clipped_flag = 1;
		*y_min = screen_min_y;
	}
	if (*y_max < *y_min)
	{
		clipped_flag = 1;
		*y_max = *y_min;
	}
	if (*y_max > ui_viewport_y2)
	{
		clipped_flag = 1;
		*y_max = ui_viewport_y2;
	}
	if (*y_max > screen_max_y)
	{
		clipped_flag = 1;
		*y_max = screen_max_y;
	}
	if (*y_min > *y_max)
	{
		clipped_flag = 1;
		*y_min = *y_max;
	}
	return clipped_flag;
}

// FUNCTION: 0x48e670
void ui_get_clip_area(float *x_min, float *y_min, float *x_max, float *y_max)
{
	*x_min = floor(ui_viewport_x1);
	*y_min = floor(ui_viewport_y1);
	*x_max = floor(ui_viewport_x2);
	*y_max = floor(ui_viewport_y2);
}

// FUNCTION: 0x48e6d0
void ui_set_viewport(float x1, float y1, float x2, float y2)
{
	ui_viewport_x1 = x1;
	ui_viewport_x2 = x2;
	ui_viewport_y1 = y1;
	ui_viewport_y2 = y2;
}

// FUNCTION: 0x48e700
void ui_set_master_viewport(float x1, float y1, float x2, float y2)
{
	master_ui_viewport_x1 = x1;
	master_ui_viewport_x2 = x2;
	master_ui_viewport_y1 = y1;
	master_ui_viewport_y2 = y2;
}

// FUNCTION: 0x48e730
void ui_get_master_viewport(float *x1, float *y1, float *x2, float *y2)
{
	*x1 = master_ui_viewport_x1;
	*x2 = master_ui_viewport_x2;
	*y1 = master_ui_viewport_y1;
	*y2 = master_ui_viewport_y2;
}
