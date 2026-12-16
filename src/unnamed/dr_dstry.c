/* driver entity destruction (dr_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4e6200
void destroy_driver_entity_fn(ENTITY *en)
{
	void *data = en->data;

	delete_entity_from_parents_child_list(en, 0x19);
	delete_entity_from_parents_child_list(en, 0xb);
	safe_free(get_game_memory_pool(0x23), data);
	set_free_entity(en);
}

// FUNCTION: 0x4e6240
void destroy_driver_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4e6250
void kill_driver_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4e6260
void overload_driver_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_DRIVER] = destroy_driver_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_DRIVER] = destroy_driver_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_DRIVER] = kill_driver_entity_fn;
}
