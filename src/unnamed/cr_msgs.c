/* cr_msgs.c (our name, after FR2's and TIR's file layout): the messages a car answers. The function's name is FR2's. */

#include <entity.h>

// FUNCTION: 0x4dfec0
void overload_car_message_responses(void)
{
	overload_mobile_message_responses(ENTITY_TYPE_CAR);
}
