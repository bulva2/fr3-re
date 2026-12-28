/* The effect on a player's view while their car is in the slipstream of another (src/unnamed/drafting.c). Header name is ours;
   names are FR2's. */
#ifndef DRAFTING_H
#define DRAFTING_H

#include <rgb.h>
#include <entity.h>

extern void initialise_application_drafting_effect(void);
extern void update_drafting_speed_streaks(float strength);
extern void set_application_drafting_effect_enabled(int player_index, int enabled);
extern void set_application_drafting_effect_colour(int player_index, RGB_COLOUR col);
extern void set_application_drafting_effect_strength(int player_index, float strength);
extern int get_application_drafting_effect_enabled(int player_index);
extern RGB_COLOUR get_application_drafting_effect_colour(int player_index);
extern float get_application_drafting_effect_strength(int player_index);
extern void update_boost_effect_time(float delta_time);
extern float get_boost_effect_time(void);

extern void initialise_drafting_gameplay(void);
extern void update_player_drafting_effect(ENTITY *car);
extern ENTITY *get_drafting_target(void);

#endif
