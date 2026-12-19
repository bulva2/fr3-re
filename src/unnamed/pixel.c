/* Object 56 (file name unknown): converting colours to and from the pixel formats of the 2D surface, and single pixels.
   Names are ours. */

#include <rgb.h>

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

extern void *data_58cf68;
extern char *func_417fb0(void *surface);
extern int func_417fa0(void *surface);
extern int func_417d80(void *surface);
extern int func_418020(void *surface);
extern UI_PIXEL_VIEWPORT ui_pixel_viewport;
extern int data_637438;
extern int data_63743c;
extern int data_637440;
extern unsigned int data_637444;
extern unsigned int data_637448;
extern int data_63744c;
extern int data_637450;
extern unsigned int data_637454;
extern int data_637458;
extern int data_63745c;
extern unsigned int data_637460;
extern unsigned int data_637464;
extern unsigned int data_637468;
extern unsigned int data_63746c;
extern unsigned int data_637470;
extern int data_637474;

// FUNCTION: 0x41a850
void func_41a850(int x, int y, RGB_COLOUR colour)
{
	unsigned int red;
	unsigned int green;
	unsigned int blue;
	unsigned int alpha;

	if (!func_418020(data_58cf68))
		return;
	if (func_417d80(data_58cf68) == 2)
	{
		red = colour.r << 24;
		green = colour.g << 24;
		blue = colour.b << 24;
		alpha = colour.a << 24;
		red &= data_637460;
		green &= data_637454;
		blue &= data_637464;
		alpha &= data_637468;
		red >>= data_63743c;
		green >>= data_637440;
		blue >>= data_63744c;
		alpha >>= data_63745c;
		((unsigned short *)(y * func_417fa0(data_58cf68) + func_417fb0(data_58cf68)))[x] = red | green | blue | alpha;
	}
	else
	{
		red = colour.r << 24;
		green = colour.g << 24;
		blue = colour.b << 24;
		alpha = colour.a << 24;
		red &= data_637460;
		green &= data_637454;
		blue &= data_637464;
		alpha &= data_637468;
		red >>= data_63743c;
		green >>= data_637440;
		blue >>= data_63744c;
		alpha >>= data_63745c;
		((unsigned int *)(y * func_417fa0(data_58cf68) + func_417fb0(data_58cf68)))[x] = red | green | blue | alpha;
	}
}

// FUNCTION: 0x41a9b0
void func_41a9b0(int x, int y, unsigned short pixel)
{
	((unsigned short *)(y * func_417fa0(data_58cf68) + func_417fb0(data_58cf68)))[x] = pixel;
}

// FUNCTION: 0x41a9e0
void func_41a9e0(int x, int y, RGB_COLOUR colour)
{
	if (x >= ui_pixel_viewport.x1 && x <= ui_pixel_viewport.x2 && y >= ui_pixel_viewport.y1 && y <= ui_pixel_viewport.y2)
		func_41a850(x, y, colour);
}

// FUNCTION: 0x41aa10
void func_41aa10(int x, int y, RGB_COLOUR *colour)
{
	unsigned short pixel = ((unsigned short *)(y * func_417fa0(data_58cf68) + func_417fb0(data_58cf68)))[x];
	unsigned int red = pixel << data_63743c;
	unsigned int green = pixel << data_637440;
	unsigned int blue = pixel << data_63744c;
	unsigned int alpha = pixel << data_63745c;

	red &= data_637460;
	green &= data_637454;
	blue &= data_637464;
	alpha &= data_637468;
	colour->r = red >> 24;
	colour->g = green >> 24;
	colour->b = blue >> 24;
	colour->a = alpha >> 24;
}

// FUNCTION: 0x41aac0
int func_41aac0(int x, int y)
{
	unsigned short pixel = ((unsigned short *)(y * func_417fa0(data_58cf68) + func_417fb0(data_58cf68)))[x];

	return pixel;
}

// FUNCTION: 0x41aaf0
int func_41aaf0(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;
	unsigned int alpha = colour.a << 24;

	red &= data_637460;
	green &= data_637454;
	blue &= data_637464;
	alpha &= data_637468;
	red >>= data_63743c;
	green >>= data_637440;
	blue >>= data_63744c;
	alpha >>= data_63745c;
	return (unsigned short)(red | green | blue | alpha);
}

// FUNCTION: 0x41ab80
RGB_COLOUR func_41ab80(unsigned short pixel)
{
	RGB_COLOUR colour;
	unsigned int red = pixel << data_63743c;
	unsigned int green = pixel << data_637440;
	unsigned int blue = pixel << data_63744c;
	unsigned int alpha = pixel << data_63745c;

	red &= data_637460;
	green &= data_637454;
	blue &= data_637464;
	alpha &= data_637468;
	colour.r = red >> 24;
	colour.g = green >> 24;
	colour.b = blue >> 24;
	colour.a = alpha >> 24;
	return colour;
}

// FUNCTION: 0x41ac00
int func_41ac00(RGB_COLOUR colour)
{
	unsigned int red = colour.r << 24;
	unsigned int green = colour.g << 24;
	unsigned int blue = colour.b << 24;
	unsigned int alpha = colour.a << 24;

	red &= data_637444;
	green &= data_637470;
	blue &= data_637448;
	alpha &= data_63746c;
	red >>= data_637450;
	green >>= data_637458;
	blue >>= data_637474;
	alpha >>= data_637438;
	return (unsigned short)(red | green | blue | alpha);
}

// FUNCTION: 0x41ac90
RGB_COLOUR func_41ac90(unsigned short pixel)
{
	RGB_COLOUR colour;
	unsigned int red = pixel << data_637450;
	unsigned int green = pixel << data_637458;
	unsigned int blue = pixel << data_637474;
	unsigned int alpha = pixel << data_637438;

	red &= data_637444;
	green &= data_637470;
	blue &= data_637448;
	alpha &= data_63746c;
	colour.r = red >> 24;
	colour.g = green >> 24;
	colour.b = blue >> 24;
	colour.a = alpha >> 24;
	return colour;
}
