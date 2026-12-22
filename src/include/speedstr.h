/* Speed streaks (src/unnamed/speedstr.c). Header name is ours. */
#ifndef SPEEDSTR_H
#define SPEEDSTR_H

#include <rgb.h>
#include <obj3d.h>

extern void initialise_speed_streaks(void);
extern void set_speed_streak_texture(TEXTURE *texture);
extern void update_speed_streaks(float speed, float unused);
extern void draw_speed_streaks(float x1, float y1, float x2, float y2, float centre_x, float centre_y, RGB_COLOUR centre_colour,
	RGB_COLOUR colour, float strength);

#endif
