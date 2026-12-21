/* \modules5\graphics\colour.c: the engine's named colours. Header name is ours. */
#ifndef COLOUR_H
#define COLOUR_H

#include <rgb.h>

extern RGB_COLOUR sys_col_black;
extern RGB_COLOUR sys_col_white;
extern RGB_COLOUR sys_col_grey;
extern RGB_COLOUR sys_col_red;
extern RGB_COLOUR sys_col_green;
extern RGB_COLOUR sys_col_blue;
extern RGB_COLOUR sys_col_yellow;
extern RGB_COLOUR sys_col_light_grey;
extern RGB_COLOUR sys_col_light_red;
extern RGB_COLOUR sys_col_light_green;
extern RGB_COLOUR sys_col_light_blue;
extern RGB_COLOUR sys_col_dark_grey;
extern RGB_COLOUR sys_col_dark_red;
extern RGB_COLOUR sys_col_dark_green;
extern RGB_COLOUR sys_col_dark_blue;
extern RGB_COLOUR sys_col_cyan;
extern RGB_COLOUR sys_col_magenta;
extern RGB_COLOUR sys_col_sky_blue;
extern RGB_COLOUR sys_col_slate_grey;
extern RGB_COLOUR sys_col_forest_green;
extern RGB_COLOUR sys_col_ultramarine;
extern RGB_COLOUR sys_col_sea_blue;
extern RGB_COLOUR sys_col_aquamarine;
extern RGB_COLOUR sys_col_gold;
extern RGB_COLOUR sys_col_sandy_brown;
extern RGB_COLOUR sys_col_amber;

extern void initialise_graphics_colours(void);
extern RGB_COLOUR scale_rgb_colour(RGB_COLOUR colour, float scale);

#endif
