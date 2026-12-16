/* Entity system, up_msgs.c (FR2's layout): keeps update_entities() on track when the entity it would go to next leaves the
   list. Names from FR2. */

#include <entity.h>

// FUNCTION: 0x4d2110
int response_to_unlink_child(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	LIST_TYPES type = va_arg(*pargs, LIST_TYPES);

	if (type == LIST_TYPE_UPDATE && sender == update_succ)
		update_succ = fn_get_entity_child_succ[update_succ->type][LIST_TYPE_UPDATE](sender, LIST_TYPE_UPDATE);
	return 1;
}

// FUNCTION: 0x4d2160
void overload_update_message_responses(void)
{
	overload_message_response(ENTITY_TYPE_UPDATE, MESSAGE_TYPE_UNLINK_CHILD, response_to_unlink_child);
}
