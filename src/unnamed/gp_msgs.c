/* Entity system, gp_msgs.c (FR2's layout): puts the messages sent to the gameplay entity on its message list. Names from FR2,
   except response_to_ai and response_to_gameplay_364. */

#include <stddef.h>
#include <math.h>
#include <entity.h>

extern void add_to_gameplay_message_list(message_types message_type, ENTITY *sender, ENTITY *target, float force);

// FUNCTION: 0x4f17c0
int response_to_per_frame(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	add_to_gameplay_message_list(message_type, sender, NULL, 0.0f);
	return 1;
}

// FUNCTION: 0x4f17e0
int response_to_per_obstacle_collision(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	ENTITY *target = va_arg(*pargs, ENTITY *);
	float force = (float)va_arg(*pargs, double);

	force = (float)fabs(force);
	add_to_gameplay_message_list(message_type, sender, target, force);
	return 1;
}

// FUNCTION: 0x4f1820
int response_to_gameplay_364(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	ENTITY *target = va_arg(*pargs, ENTITY *);
	float force = (float)va_arg(*pargs, double);

	force = (float)fabs(force);
	add_to_gameplay_message_list(message_type, sender, target, force);
	return 1;
}

// FUNCTION: 0x4f1860
int response_to_ai(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	ENTITY *target = va_arg(*pargs, ENTITY *);

	add_to_gameplay_message_list(message_type, sender, target, 0.0f);
	return 1;
}

// FUNCTION: 0x4f1880
int response_to_per_car_collision(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	ENTITY *target = va_arg(*pargs, ENTITY *);

	add_to_gameplay_message_list(message_type, sender, target, 0.0f);
	return 1;
}

// FUNCTION: 0x4f18a0
int response_to_drafting(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	ENTITY *target = va_arg(*pargs, ENTITY *);

	add_to_gameplay_message_list(message_type, sender, target, 0.0f);
	return 1;
}

// FUNCTION: 0x4f18c0
int response_to_per_lap(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	add_to_gameplay_message_list(message_type, sender, NULL, 0.0f);
	return 1;
}

// FUNCTION: 0x4f18e0
int response_to_end_race(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	add_to_gameplay_message_list(message_type, sender, NULL, 0.0f);
	return 1;
}

// FUNCTION: 0x4f1900
int response_to_pause_race(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	add_to_gameplay_message_list(message_type, sender, NULL, 0.0f);
	return 1;
}

// FUNCTION: 0x4f1920
void overload_gameplay_message_responses(void)
{
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_PER_FRAME, response_to_per_frame);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_PER_OBSTACLE_COLLISION, response_to_per_obstacle_collision);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_364, response_to_gameplay_364);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_AI, response_to_ai);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_PER_CAR_COLLISION, response_to_per_car_collision);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_PER_LAP, response_to_per_lap);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_DRAFTING, response_to_drafting);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_END_RACE, response_to_end_race);
	overload_message_response(ENTITY_TYPE_GAMEPLAY, MESSAGE_TYPE_GAMEPLAY_PAUSE_RACE, response_to_pause_race);
}
