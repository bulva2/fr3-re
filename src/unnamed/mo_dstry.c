/* mounting entity destruction (mo_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void deinitialise_mounting_entity(ENTITY *en);

// FUNCTION: 0x4d6390
void destroy_mounting_entity_fn(ENTITY *en)
{
	void *data = en->data;

	delete_entity_from_parents_child_list(en, 0xf);
	delete_entity_from_parents_child_list(en, 3);
	delete_entity_from_parents_child_list(en, 0x19);
	deinitialise_mounting_entity(en);
	safe_free(get_game_memory_pool(0x27), data);
	set_free_entity(en);
}

// FUNCTION: 0x4d63e0
void destroy_mounting_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4d63f0
void kill_mounting_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4d6400
void overload_mounting_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_MOUNTING] = destroy_mounting_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_MOUNTING] = destroy_mounting_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_MOUNTING] = kill_mounting_entity_fn;
}
