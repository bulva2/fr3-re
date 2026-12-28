/* cr_ai.c: how fast the computer's cars drive. Header name is ours. */
#ifndef CR_AI_H
#define CR_AI_H

#include <entity.h>

extern void update_ai_car_model(ENTITY *car_en);	/* cr_ai.c */
extern void calculate_ai_car_catchup_values(void);
extern float get_ai_car_maximum_acceleration(ENTITY *car_en);

#endif
