/* Entity system, se_msgs.c (our name, after FR2's file layout). */

#include <entity.h>

// FUNCTION: 0x4dbef0
void overload_sound_effect_message_responses(void)
{
	overload_mobile_message_responses(ENTITY_TYPE_SOUND_EFFECT);
}
