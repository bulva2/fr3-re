/* Entity system, ac_dstry.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);

// FUNCTION: 0x4ed210
void destroy_action_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4edf10(en, 0x2);
	func_4edf10(en, 0x19);
	safe_free(get_game_memory_pool(0x1f), data);
	func_4ee610(en);
}

// FUNCTION: 0x4ed250
void overload_action_destroy_functions(void)
{
	/* this order gives the original's (destroy, family, kill): Watcom emits the first store of a run last */
	destroy_table_8dba58[ENTITY_TYPE_ACTION] = destroy_action_entity_fn;
	destroy_table_8db9c0[ENTITY_TYPE_ACTION] = destroy_action_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_ACTION] = destroy_action_entity_fn;
}
