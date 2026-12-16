/* update entity destruction (up_dstry.c in FR2's layout; our file name).  */

#include <stddef.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))

// FUNCTION: 0x4d1de0
void destroy_update_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 0x19);
	delete_entity_from_parents_child_list(en, 0x19);
	set_update_entity(FIELD(en->data, 0x14, int), NULL);
	update_succ = 0;
	safe_free(get_game_memory_pool(0x31), data);
	set_free_entity(en);
}

// FUNCTION: 0x4d1e30
void destroy_update_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, 0x19);
	destroy_entity(en);
}

// FUNCTION: 0x4d1e50
void overload_update_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_UPDATE] = destroy_update_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_UPDATE] = destroy_update_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_UPDATE] = destroy_update_entity_fn;
}
