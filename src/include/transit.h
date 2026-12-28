/* transit.c: A timed transition: a state, a progress value that update_transition advances by speed / duration until it reaches 1, and a
   rectangle (fractions of the screen) with a colour. Header name is ours. */
#ifndef TRANSIT_H
#define TRANSIT_H

#include <rgb.h>

extern void set_transition_state(int state);
extern int get_transition_state(void);
extern float get_transition_progress(void);
extern void reset_transition(void);
extern void set_transition_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour);
extern void get_transition_screen_rectangle(int *x1, int *y1, int *x2, int *y2, RGB_COLOUR *colour);
extern void set_transition_value(float value);
extern float get_transition_value(void);
extern void set_transition_speed(float speed);
extern int update_transition(int next_state);

#endif
