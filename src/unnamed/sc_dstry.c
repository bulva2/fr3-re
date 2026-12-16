/* Entity system, sc_dstry.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4eb230
void destroy_sector_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 0x10);
	safe_free(get_game_memory_pool(0x2a), data);
	set_free_entity(en);
}

// FUNCTION: 0x4eb260
void overload_sector_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_SECTOR] = destroy_sector_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_SECTOR] = destroy_sector_entity_fn;
	fn_kill_entity[ENTITY_TYPE_SECTOR] = destroy_sector_entity_fn;
}
