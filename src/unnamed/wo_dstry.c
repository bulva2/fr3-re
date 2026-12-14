/* world entity destruction (wo_dstry.c in FR2's layout; our file name).  */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4ee100(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);
extern void func_4ed9e0(ENTITY *en);
extern void func_4ed9f0(ENTITY *en, int n);

// FUNCTION: 0x4d2290
void destroy_world_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4ee100(en, 0xd);
	func_4ee100(en, 0x19);
	func_4ee100(en, 0x12);
	func_4ee100(en, 0x16);
	safe_free(get_game_memory_pool(0x32), data);
	func_4ee610(en);
}

// FUNCTION: 0x4d22f0
void destroy_world_entity_family_fn(ENTITY *en)
{
	func_4ed9f0(en, 0xd);
	func_4ed9f0(en, 0x12);
	func_4ed9f0(en, 0x19);
	func_4ed9f0(en, 0x16);
	func_4ed9e0(en);
}

// FUNCTION: 0x4d2330
void overload_world_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_WORLD] = destroy_world_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_WORLD] = destroy_world_entity_family_fn;
	destroy_table_8dba58[ENTITY_TYPE_WORLD] = destroy_world_entity_fn;
}
