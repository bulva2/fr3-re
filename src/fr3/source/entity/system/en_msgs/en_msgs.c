/* \fr3\source\entity\system\en_msgs\en_msgs.c: messages between entities. File and function names from FR2. */

#include <stddef.h>
#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void overload_bonus_message_responses(void);
extern void overload_camera_message_responses(void);
extern void overload_car_message_responses(void);
extern void overload_director_message_responses(void);
extern void overload_driver_message_responses(void);
extern void overload_gameplay_message_responses(void);
extern void overload_ghost_message_responses(void);
extern void overload_mounting_message_responses(void);
extern void overload_obstacle_message_responses(void);
extern void overload_session_message_responses(void);
extern void overload_team_message_responses(void);
extern void overload_track_message_responses(void);
extern void overload_trigs_message_responses(void);
extern void overload_update_message_responses(void);
extern void overload_world_message_responses(void);

MESSAGE_RESPONSE message_responses[NUM_ENTITY_TYPES][NUM_MESSAGE_TYPES];

// FUNCTION: 0x4ee6e0
int default_message_response(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs)
{
	return 0;
}

// FUNCTION: 0x4ee6f0
void notify_entity(int message_type, ENTITY *receiver, ENTITY *sender, ...)
{
	va_list pargs;
	MESSAGE_RESPONSE *overload;

	va_start(pargs, sender);
	overload = &message_responses[receiver->type][message_type];
	if (!overload->succ)
		overload->function(message_type, receiver, sender, &pargs);
	else
		while (overload)
		{
			va_list saved_pargs;
			int result;

			memcpy(&saved_pargs, &pargs, sizeof(va_list));
			result = overload->function(message_type, receiver, sender, &pargs);
			memcpy(&pargs, &saved_pargs, sizeof(va_list));
			if (!result)
				break;
			overload = overload->succ;
		}
	va_end(pargs);
}

// FUNCTION: 0x4ee7b0
void initialise_entity_message_responses(void)
{
	int i, j;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		for (j = 0; j < NUM_MESSAGE_TYPES; j++)
		{
			message_responses[i][j].function = default_message_response;
			message_responses[i][j].succ = NULL;
		}
	overload_bonus_message_responses();
	overload_camera_message_responses();
	overload_car_message_responses();
	overload_director_message_responses();
	overload_driver_message_responses();
	overload_gameplay_message_responses();
	overload_ghost_message_responses();
	overload_mounting_message_responses();
	overload_obstacle_message_responses();
	overload_session_message_responses();
	overload_team_message_responses();
	overload_track_message_responses();
	overload_trigs_message_responses();
	overload_update_message_responses();
	overload_world_message_responses();
}

// FUNCTION: 0x4ee840
void free_entity_message_responses(void)
{
	int i, j;

	for (i = 0; i < NUM_ENTITY_TYPES; i++)
		for (j = 0; j < NUM_MESSAGE_TYPES; j++)
		{
			MESSAGE_RESPONSE *this_link = message_responses[i][j].succ;

			while (this_link)
			{
				MESSAGE_RESPONSE *succ_link = this_link->succ;

				safe_free(get_game_memory_pool(0x2d), this_link);
				this_link = succ_link;
			}
		}
}

// FUNCTION: 0x4ee8a0
void reinitialise_entity_message_responses(void)
{
	free_entity_message_responses();
	initialise_entity_message_responses();
}

// FUNCTION: 0x4ee8b0
void deinitialise_entity_message_responses(void)
{
	free_entity_message_responses();
}

// FUNCTION: 0x4ee8c0
void overload_message_response(int entity_type, int message_type, MESSAGE_RESPONSE_FUNCTION fn)
{
	if (message_responses[entity_type][message_type].function == default_message_response)
		message_responses[entity_type][message_type].function = fn;
	else
	{
		MESSAGE_RESPONSE *new_link = safe_malloc_aligned_memory(get_game_memory_pool(0x2d), sizeof(MESSAGE_RESPONSE), 0);

		new_link->function = message_responses[entity_type][message_type].function;
		new_link->succ = NULL;
		message_responses[entity_type][message_type].function = fn;
		message_responses[entity_type][message_type].succ = new_link;
	}
}
