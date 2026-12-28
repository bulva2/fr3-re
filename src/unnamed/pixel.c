/* Object 56 (file name unknown): converting colours to and from the pixel formats of the 2D surface, and single pixels.
   Names are ours. The screen format's ones fit the BSS order as a set; the second format is only used here and its prefixes
   differ just to give that order. */

#include <rgb.h>
#include <safemem.h>

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

extern void *active_screen;
extern char *get_screen_data(void *surface);
extern int get_screen_pitch(void *surface);
extern int get_screen_bytes_per_pixel(void *surface);
extern int get_screen_locked(void *surface);
extern UI_PIXEL_VIEWPORT ui_pixel_viewport;
int second_format_alpha_shift;
int active_screen_red_shift;
int active_screen_green_shift;
unsigned int surface_red_mask;
unsigned int pixel_format_blue_mask;
int active_screen_blue_shift;
int second_format_red_shift;
unsigned int active_screen_green_mask;
int texture_green_shift;
int active_screen_alpha_shift;
unsigned int active_screen_red_mask;
unsigned int active_screen_blue_mask;
unsigned int active_screen_alpha_mask;
unsigned int texture_format_alpha_mask;
unsigned int second_green_mask;
int second_blue_shift;
unsigned char *lock_data;
int lock_pitch;

// FUNCTION: 0x41a850
void put_pixel_colour(int x, int y, RGB_COLOUR colour)
{
	unsigned int red;
	unsigned int green;
	unsigned int blue;
	unsigned int alpha;

	if (!get_screen_locked(active_screen))
		return;
	if (get_screen_bytes_per_pixel(active_screen) == 2)
	{
		red = colour.r << 24;
		green = colour.g << 24;
		blue = colour.b << 24;
		alpha = colour.a << 24;
		red &= active_screen_red_mask;
		green &= active_screen_green_mask;
		blue &= active_screen_blue_mask;
		alpha &= active_screen_alpha_mask;
		red >>= active_screen_red_shift;
		green >>= active_screen_green_shift;
		blue >>= active_screen_blue_shift;
		alpha >>= active_screen_alpha_shift;
		((unsigned short *)(y * get_screen_pitch(active_screen) + get_screen_data(active_screen)))[x] = red | green | blue | alpha;
	}
	else
	{
		red = colour.r << 24;
		green = colour.g << 24;
		blue = colour.b << 24;
		alpha = colour.a << 24;
		red &= active_screen_red_mask;
		green &= active_screen_green_mask;
		blue &= active_screen_blue_mask;
		alpha &= active_screen_alpha_mask;
		red >>= active_screen_red_shift;
		green >>= active_screen_green_shift;
		blue >>= active_screen_blue_shift;
		alpha >>= active_screen_alpha_shift;
		((unsigned int *)(y * get_screen_pitch(active_screen) + get_screen_data(active_screen)))[x] = red | green | blue | alpha;
	}
}

// FUNCTION: 0x41a9b0
void put_pixel_16_bit(int x, int y, unsigned short pixel)
{
	((unsigned short *)(y * get_screen_pitch(active_screen) + get_screen_data(active_screen)))[x] = pixel;
}

// FUNCTION: 0x41a9e0
void put_clipped_pixel_colour(int x, int y, RGB_COLOUR colour)
{
	if (x >= ui_pixel_viewport.x1 && x <= ui_pixel_viewport.x2 && y >= ui_pixel_viewport.y1 && y <= ui_pixel_viewport.y2)
		put_pixel_colour(x, y, colour);
}

// FUNCTION: 0x41aa10
void get_pixel_colour(int x, int y, RGB_COLOUR *colour)
{
	unsigned short pixel = ((unsigned short *)(y * get_screen_pitch(active_screen) + get_screen_data(active_screen)))[x];
	unsigned int red = pixel << active_screen_red_shift;
	unsigned int green = pixel << active_screen_green_shift;
	unsigned int blue = pixel << active_screen_blue_shift;
	unsigned int alpha = pixel << active_screen_alpha_shift;

	red &= active_screen_red_mask;
	green &= active_screen_green_mask;
	blue &= active_screen_blue_mask;
	alpha &= active_screen_alpha_mask;
	colour->r = red >> 24;
	colour->g = green >> 24;
	colour->b = blue >> 24;
	colour->a = alpha >> 24;
}

// FUNCTION: 0x41aac0
int get_pixel_16_bit(int x, int y)
{
	unsigned short pixel = ((unsigned short *)(y * get_screen_pitch(active_screen) + get_screen_data(active_screen)))[x];

	return pixel;
}

// FUNCTION: 0x41aaf0
int get_screen_pixel_from_colour(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;
	unsigned int alpha = colour.a << 24;

	red &= active_screen_red_mask;
	green &= active_screen_green_mask;
	blue &= active_screen_blue_mask;
	alpha &= active_screen_alpha_mask;
	red >>= active_screen_red_shift;
	green >>= active_screen_green_shift;
	blue >>= active_screen_blue_shift;
	alpha >>= active_screen_alpha_shift;
	return (unsigned short)(red | green | blue | alpha);
}

// FUNCTION: 0x41ab80
RGB_COLOUR get_colour_from_screen_pixel(unsigned short pixel)
{
	RGB_COLOUR colour;
	unsigned int red = pixel << active_screen_red_shift;
	unsigned int green = pixel << active_screen_green_shift;
	unsigned int blue = pixel << active_screen_blue_shift;
	unsigned int alpha = pixel << active_screen_alpha_shift;

	red &= active_screen_red_mask;
	green &= active_screen_green_mask;
	blue &= active_screen_blue_mask;
	alpha &= active_screen_alpha_mask;
	colour.r = red >> 24;
	colour.g = green >> 24;
	colour.b = blue >> 24;
	colour.a = alpha >> 24;
	return colour;
}

// FUNCTION: 0x41ac00
int get_texture_pixel_from_colour(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;
	unsigned int alpha = colour.a << 24;

	red &= surface_red_mask;
	green &= second_green_mask;
	blue &= pixel_format_blue_mask;
	alpha &= texture_format_alpha_mask;
	red >>= second_format_red_shift;
	green >>= texture_green_shift;
	blue >>= second_blue_shift;
	alpha >>= second_format_alpha_shift;
	return (unsigned short)(red | green | blue | alpha);
}

// FUNCTION: 0x41ac90
RGB_COLOUR get_colour_from_texture_pixel(unsigned short pixel)
{
	RGB_COLOUR colour;
	unsigned int red = pixel << second_format_red_shift;
	unsigned int green = pixel << texture_green_shift;
	unsigned int blue = pixel << second_blue_shift;
	unsigned int alpha = pixel << second_format_alpha_shift;

	red &= surface_red_mask;
	green &= second_green_mask;
	blue &= pixel_format_blue_mask;
	alpha &= texture_format_alpha_mask;
	colour.r = red >> 24;
	colour.g = green >> 24;
	colour.b = blue >> 24;
	colour.a = alpha >> 24;
	return colour;
}
