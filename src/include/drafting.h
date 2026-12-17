/* The effect on a player's view while their car is in the slipstream of another (src/unnamed/drafting.c). Header name is ours;
   names are FR2's. */
#ifndef DRAFTING_H
#define DRAFTING_H

#include <rgb.h>

extern void initialise_application_drafting_effect(void);
extern void func_51a6f0(float strength);
extern void set_application_drafting_effect_enabled(int player_index, int enabled);
extern void set_application_drafting_effect_colour(int player_index, RGB_COLOUR col);
extern void set_application_drafting_effect_strength(int player_index, float strength);
extern int get_application_drafting_effect_enabled(int player_index);
extern RGB_COLOUR get_application_drafting_effect_colour(int player_index);
extern float get_application_drafting_effect_strength(int player_index);
extern void func_51a7f0(float delta_time);
extern float func_51a810(void);

#endif
