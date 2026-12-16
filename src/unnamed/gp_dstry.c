/* gameplay entity destruction (gp_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4f0650
void destroy_gameplay_entity_fn(ENTITY *en)
{
	void *data = en->data;

	delete_entity_from_parents_child_list(en, 0xd);
	delete_entity_from_parents_child_list(en, 0x19);
	safe_free(get_game_memory_pool(0x24), data);
	set_free_entity(en);
}

// FUNCTION: 0x4f0690
void destroy_gameplay_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4f06a0
void kill_gameplay_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4f06b0
void overload_gameplay_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_GAMEPLAY] = destroy_gameplay_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_GAMEPLAY] = destroy_gameplay_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_GAMEPLAY] = kill_gameplay_entity_fn;
}
