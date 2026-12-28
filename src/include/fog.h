/* fog.c: linear fog, set as Direct3D render states. Header name is ours. */
#ifndef FOG_H
#define FOG_H

#include <rgb.h>

extern void set_fog_values(int enabled, RGB_COLOUR colour, float start, float end, float unused1, float unused2);
extern void set_fog_render_states(void);

#endif
