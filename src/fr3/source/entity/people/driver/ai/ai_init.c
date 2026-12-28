/* \fr3\source\entity\people\driver\ai\ai_init.c: the starting state of a computer driver's decisions. Names are FR2's.
   Original range 0x4e6bf0-0x4e6cbf. */

#include <string.h>
#include <debug.h>
#include <gametype.h>
#include <entity.h>
#include <ent_data.h>
#include <ai.h>

extern ENTITY *get_session_entity(void);

// FUNCTION: 0x4e6c20
void initialise_ai_gameplay_ptr(int game_type)
{
	GAMEPLAY_ENTITY *raw = get_gameplay_entity()->data;

	switch (game_type)
	{
		case GAME_TYPE_RACING:
		case GAME_TYPE_RACING_BOOST:
		case GAME_TYPE_ELIMINATION:
		case GAME_TYPE_OVERTAKE:
		case GAME_TYPE_DUEL:
		case GAME_TYPE_DRAFTING:
		case GAME_TYPE_RACELINE:
		case GAME_TYPE_RELAY:
		case GAME_TYPE_DRIVING_SKILLS:
		case GAME_TYPE_SECONDS_OUT:
		case GAME_TYPE_TIMEATTACK:
			raw->gameplay_ai_function_ptr = (void *)ai_generate_racing_intention;
			break;
		default:
#line 107 "\fr3\source\entity\people\driver\ai\ai_init.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown game type %d", game_type);
			break;
	}
}

// FUNCTION: 0x4e6c70
void initialise_ai_perception(AI_PERCEPTION *perceptions)
{
	memset(perceptions, 0, sizeof(AI_PERCEPTION));
}

// FUNCTION: 0x4e6c90
void initialise_ai_action(AI_ACTION *action)
{
	ENTITY *session = get_session_entity();

	memset(action, 0, sizeof(AI_ACTION));
	action->speed_limit = ((SESSION_ENTITY *)session->data)->speed_limit;
	action->radius_modifier = 1.0f;
}
