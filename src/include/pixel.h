/* pixel.c: converting colours to and from the pixel formats of the 2D surface, and single pixels. Header name is ours. */
#ifndef PIXEL_H
#define PIXEL_H

#include <rgb.h>

extern void put_pixel_colour(int x, int y, RGB_COLOUR colour);
extern int get_screen_pixel_from_colour(RGB_COLOUR colour);

#endif
