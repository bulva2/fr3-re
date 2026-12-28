/* The viewport of the 2D drawing in pixels (viewport.c). Header name is ours. */
#ifndef _VIEWPORT_H
#define _VIEWPORT_H

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

extern UI_PIXEL_VIEWPORT ui_pixel_viewport;

#endif
