/* mounting entity destruction (mo_dstry.c in FR2's layout; our file name).  */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);
extern void func_4ed9e0(ENTITY *en);
extern void func_4d6850(ENTITY *en);

// FUNCTION: 0x4d6390
void destroy_mounting_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4edf10(en, 0xf);
	func_4edf10(en, 3);
	func_4edf10(en, 0x19);
	func_4d6850(en);
	safe_free(get_game_memory_pool(0x27), data);
	func_4ee610(en);
}

// FUNCTION: 0x4d63e0
void destroy_mounting_entity_family_fn(ENTITY *en)
{
	func_4ed9e0(en);
}

// FUNCTION: 0x4d63f0
void kill_mounting_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4d6400
void overload_mounting_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_MOUNTING] = destroy_mounting_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_MOUNTING] = destroy_mounting_entity_family_fn;
	destroy_table_8dba58[ENTITY_TYPE_MOUNTING] = kill_mounting_entity_fn;
}
