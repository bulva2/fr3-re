/* Entity system, session.c (our name, after FR2's file layout): the session entity. Names from FR2's pattern. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>

ENTITY *session_entity = NULL;
void set_session_entity(ENTITY *en);

// FUNCTION: 0x4eb370
ENTITY *create_session_entity(void)
{
	ENTITY *en = create_entity(ENTITY_TYPE_SESSION, ENTITY_ATTR_END);

	set_session_entity(en);
	return en;
}

// FUNCTION: 0x4eb390
void destroy_session_entity(void)
{
	fn_destroy_entity_family[session_entity->type](session_entity);
	set_session_entity(NULL);
}

// FUNCTION: 0x4eb3b0
void set_session_entity(ENTITY *en)
{
	session_entity = en;
}

// FUNCTION: 0x4eb3c0
ENTITY *get_session_entity(void)
{
	return session_entity;
}

/* The session's first sound effect that is a static sample. */
// FUNCTION: 0x4eb3d0
ENTITY *get_session_static_sound_effect(ENTITY *session)
{
	ENTITY *found = NULL;
	ENTITY *en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_SOUND_EFFECT](session, LIST_TYPE_SESSION_SOUND_EFFECT);

	while (en && !found)
	{
		int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;

		if (sub_type == 3)
			found = en;
		en = fn_get_entity_child_succ[en->type][LIST_TYPE_SESSION_SOUND_EFFECT](en, LIST_TYPE_SESSION_SOUND_EFFECT);
	}

	return found;
}
