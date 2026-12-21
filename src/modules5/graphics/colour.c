/* \modules5\graphics\colour.c (TIR's file and names, grey, light_green, light_blue and dark_grey after its pattern; the exe has no
   path): the engine's named colours. scale_rgb_colour is ours. Original range 0x40e900-0x40ed1b. */

#include <debug.h>
#include <safestr.h>
#include <colour.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

RGB_COLOUR sys_col_black;
RGB_COLOUR sys_col_white;
RGB_COLOUR sys_col_grey;
RGB_COLOUR sys_col_red;
RGB_COLOUR sys_col_green;
RGB_COLOUR sys_col_blue;
RGB_COLOUR sys_col_yellow;
RGB_COLOUR sys_col_light_grey;
RGB_COLOUR sys_col_light_red;
RGB_COLOUR sys_col_light_green;
RGB_COLOUR sys_col_light_blue;
RGB_COLOUR sys_col_dark_grey;
RGB_COLOUR sys_col_dark_red;
RGB_COLOUR sys_col_dark_green;
RGB_COLOUR sys_col_dark_blue;
RGB_COLOUR sys_col_cyan;
RGB_COLOUR sys_col_magenta;
RGB_COLOUR sys_col_sky_blue;
RGB_COLOUR sys_col_slate_grey;
RGB_COLOUR sys_col_forest_green;
RGB_COLOUR sys_col_ultramarine;
RGB_COLOUR sys_col_sea_blue;
RGB_COLOUR sys_col_aquamarine;
RGB_COLOUR sys_col_gold;
RGB_COLOUR sys_col_sandy_brown;
RGB_COLOUR sys_col_amber;

// FUNCTION: 0x40e900
void initialise_graphics_colours(void)
{
	sys_col_black.r = 0;
	sys_col_black.g = 0;
	sys_col_black.b = 0;
	sys_col_black.a = 255;

	sys_col_white.r = 255;
	sys_col_white.g = 255;
	sys_col_white.b = 255;
	sys_col_white.a = 255;

	sys_col_grey.r = 0x80;
	sys_col_grey.g = 0x80;
	sys_col_grey.b = 0x80;
	sys_col_grey.a = 255;

	sys_col_red.r = 255;
	sys_col_red.g = 0;
	sys_col_red.b = 0;
	sys_col_red.a = 255;

	sys_col_green.r = 0;
	sys_col_green.g = 255;
	sys_col_green.b = 0;
	sys_col_green.a = 255;

	sys_col_blue.r = 0;
	sys_col_blue.g = 0;
	sys_col_blue.b = 255;
	sys_col_blue.a = 255;

	sys_col_dark_grey.r = 0x40;
	sys_col_dark_grey.g = 0x40;
	sys_col_dark_grey.b = 0x40;
	sys_col_dark_grey.a = 255;

	sys_col_dark_red.r = 0x96;
	sys_col_dark_red.g = 0;
	sys_col_dark_red.b = 0;
	sys_col_dark_red.a = 255;

	sys_col_dark_green.r = 0;
	sys_col_dark_green.g = 0x96;
	sys_col_dark_green.b = 0;
	sys_col_dark_green.a = 255;

	sys_col_dark_blue.r = 0;
	sys_col_dark_blue.g = 0;
	sys_col_dark_blue.b = 0x96;
	sys_col_dark_blue.a = 255;

	sys_col_light_grey.r = 0xc0;
	sys_col_light_grey.g = 0xc0;
	sys_col_light_grey.b = 0xc0;
	sys_col_light_grey.a = 255;

	sys_col_light_red.r = 255;
	sys_col_light_red.g = 0x96;
	sys_col_light_red.b = 0x96;
	sys_col_light_red.a = 255;

	sys_col_light_green.r = 0x96;
	sys_col_light_green.g = 255;
	sys_col_light_green.b = 0x96;
	sys_col_light_green.a = 255;

	sys_col_light_blue.r = 0x96;
	sys_col_light_blue.g = 0x96;
	sys_col_light_blue.b = 255;
	sys_col_light_blue.a = 255;

	sys_col_yellow.r = 255;
	sys_col_yellow.g = 255;
	sys_col_yellow.b = 0;
	sys_col_yellow.a = 255;

	sys_col_cyan.r = 0;
	sys_col_cyan.g = 255;
	sys_col_cyan.b = 255;
	sys_col_cyan.a = 255;

	sys_col_magenta.r = 255;
	sys_col_magenta.g = 0;
	sys_col_magenta.b = 255;
	sys_col_magenta.a = 255;

	sys_col_slate_grey.r = 0x70;
	sys_col_slate_grey.g = 0x80;
	sys_col_slate_grey.b = 0x90;
	sys_col_slate_grey.a = 255;

	sys_col_forest_green.r = 0x22;
	sys_col_forest_green.g = 0x8b;
	sys_col_forest_green.b = 0x22;
	sys_col_forest_green.a = 255;

	sys_col_sea_blue.r = 0x5a;
	sys_col_sea_blue.g = 0x82;
	sys_col_sea_blue.b = 0xbe;
	sys_col_sea_blue.a = 255;

	sys_col_sky_blue.r = 0x87;
	sys_col_sky_blue.g = 0xce;
	sys_col_sky_blue.b = 0xeb;
	sys_col_sky_blue.a = 255;

	sys_col_ultramarine.r = 0x12;
	sys_col_ultramarine.g = 0;
	sys_col_ultramarine.b = 0x8f;
	sys_col_ultramarine.a = 255;

	sys_col_aquamarine.r = 0x7f;
	sys_col_aquamarine.g = 255;
	sys_col_aquamarine.b = 0xd4;
	sys_col_aquamarine.a = 255;

	sys_col_gold.r = 255;
	sys_col_gold.g = 0xd7;
	sys_col_gold.b = 0;
	sys_col_gold.a = 255;

	sys_col_sandy_brown.r = 0xf4;
	sys_col_sandy_brown.g = 0xa4;
	sys_col_sandy_brown.b = 0x60;
	sys_col_sandy_brown.a = 255;

	sys_col_amber.r = 255;
	sys_col_amber.g = 0x80;
	sys_col_amber.b = 0;
	sys_col_amber.a = 255;
}

// FUNCTION: 0x40ebd0
RGB_COLOUR scale_rgb_colour(RGB_COLOUR colour, float scale)
{
	RGB_COLOUR result;
	float g;
	float r;
	float b;

	r = colour.r * scale;
	g = colour.g * scale;
	b = colour.b * scale;
	result.r = CLAMP(r, 0.0f, 255.0f);
	result.g = CLAMP(g, 0.0f, 255.0f);
	result.b = CLAMP(b, 0.0f, 255.0f);
	result.a = colour.a;
	return result;
}
