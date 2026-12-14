/* Entity system, ob_dstry.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4ee100(ENTITY *en, int n);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);

// FUNCTION: 0x4d99c0
void destroy_obstacle_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4ee100(en, 0xc);
	func_4edf10(en, 0x10);
	func_4edf10(en, 0xc);
	func_4edf10(en, 0x11);
	func_4edf10(en, 0x19);
	safe_free(get_game_memory_pool(0x28), data);
	func_4ee610(en);
}

// FUNCTION: 0x4d9a20
void overload_obstacle_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_OBSTACLE] = destroy_obstacle_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_OBSTACLE] = destroy_obstacle_entity_fn;
	destroy_table_8dba58[ENTITY_TYPE_OBSTACLE] = destroy_obstacle_entity_fn;
}
