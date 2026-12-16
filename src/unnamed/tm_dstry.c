/* team entity destruction (tm_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4eea60
void destroy_team_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 0xb);
	delete_entity_from_parents_child_list(en, 0x16);
	delete_entity_from_parents_child_list(en, 0x15);
	delete_entity_from_parents_child_list(en, 0x19);
	safe_free(get_game_memory_pool(0x2e), data);
	set_free_entity(en);
}

// FUNCTION: 0x4eeac0
void destroy_team_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, 0xb);
	destroy_entity(en);
}

// FUNCTION: 0x4eeae0
void kill_team_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4eeaf0
void overload_team_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_TEAM] = destroy_team_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_TEAM] = destroy_team_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_TEAM] = kill_team_entity_fn;
}
