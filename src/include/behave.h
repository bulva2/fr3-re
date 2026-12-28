/* What a computer driver's behaviours share: starting from a standstill, and how far ahead to look when steering. Header name is ours. */
#ifndef BEHAVE_H
#define BEHAVE_H

#include <ai.h>

extern int behave_static_race_start(ENTITY *car_en, AI_PERCEPTION *perceptions, AI_ACTION *action);
extern float get_steering_lookahead_distance(ENTITY *car_en);

#endif
