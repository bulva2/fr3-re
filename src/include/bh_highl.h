/* \fr3\source\entity\people\driver\ai\behave\bh_highl.c: what a computer driver can do ("high level behaviours"): each function fills in
   the action for one of them. Header name is ours. */
#ifndef BH_HIGHL_H
#define BH_HIGHL_H

#include <ai.h>
#include <entity.h>

extern int behave_avoidance(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_return_to_racing_line(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_maintain_offset(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_stop(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_turn_around(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_return_to_track(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int behave_reverse(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern int stop_steering_if_car_rolling_in_direction(ENTITY *car_en, AI_ACTION *action, float direction);
extern void limit_acceleration_of_slipping_wheels(ENTITY *car_en, AI_ACTION *action);
extern void steer_against_slide(ENTITY *car_en, AI_ACTION *action);

#endif
