/* fog.c: linear fog, set as Direct3D render states. Header name is ours. */
#ifndef FOG_H
#define FOG_H

#include <rgb.h>

extern void set_fog_values(int enabled, RGB_COLOUR colour, float start, float end, float unused1, float unused2);
extern void set_fog_render_states(void);

extern float fog_value;
extern float fog_end;
extern RGB_COLOUR fog_colour;
extern RGB_COLOUR fog_specular_colour;
extern float fog_minimum;

#endif
