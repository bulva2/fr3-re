/* Entity system, ss_dstry.c (our name, after FR2's file layout). Names from FR2's pattern. */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4eb490
void destroy_session_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, LIST_TYPE_DIRECTOR);
	unlink_entity_children(en, LIST_TYPE_SESSION_CAR);
	unlink_entity_children(en, LIST_TYPE_SESSION_TEAM);
	unlink_entity_children(en, LIST_TYPE_TRACK);
	destroy_entity_children(en, LIST_TYPE_SESSION_SOUND_EFFECT);
	delete_entity_from_parents_child_list(en, LIST_TYPE_SESSION);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(0x2b), data);
	set_free_entity(en);
}

// FUNCTION: 0x4eb510
void destroy_session_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, LIST_TYPE_DIRECTOR);
	destroy_entity_children(en, LIST_TYPE_SESSION_CAR);
	destroy_entity_children(en, LIST_TYPE_SESSION_SOUND_EFFECT);
	destroy_entity_children(en, LIST_TYPE_SESSION_TEAM);
	destroy_entity_children(en, LIST_TYPE_TRACK);
	destroy_entity(en);
}

// FUNCTION: 0x4eb560
void kill_session_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4eb570
void overload_session_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_SESSION] = destroy_session_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_SESSION] = destroy_session_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_SESSION] = kill_session_entity_fn;
}
