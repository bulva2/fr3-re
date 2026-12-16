/* Entity system, tr_dstry.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4efbc0
void destroy_trigs_entity_fn(ENTITY *en)
{
	void *data = en->data;

	delete_entity_from_parents_child_list(en, 0x18);
	delete_entity_from_parents_child_list(en, 0x19);
	safe_free(get_game_memory_pool(0x30), data);
	set_free_entity(en);
}

// FUNCTION: 0x4efc00
void overload_trigs_destroy_functions(void)
{
	/* this order gives the original's (destroy, family, kill): Watcom emits the first store of a run last */
	fn_kill_entity[ENTITY_TYPE_TRIGS] = destroy_trigs_entity_fn;
	fn_destroy_entity[ENTITY_TYPE_TRIGS] = destroy_trigs_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_TRIGS] = destroy_trigs_entity_fn;
}
