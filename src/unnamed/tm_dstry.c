/* team entity destruction (tm_dstry.c in FR2's layout; our file name).  */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4ee100(ENTITY *en, int n);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);
extern void func_4ed9e0(ENTITY *en);
extern void func_4ed9f0(ENTITY *en, int n);

// FUNCTION: 0x4eea60
void destroy_team_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4ee100(en, 0xb);
	func_4edf10(en, 0x16);
	func_4edf10(en, 0x15);
	func_4edf10(en, 0x19);
	safe_free(get_game_memory_pool(0x2e), data);
	func_4ee610(en);
}

// FUNCTION: 0x4eeac0
void destroy_team_entity_family_fn(ENTITY *en)
{
	func_4ed9f0(en, 0xb);
	func_4ed9e0(en);
}

// FUNCTION: 0x4eeae0
void kill_team_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4eeaf0
void overload_team_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_TEAM] = destroy_team_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_TEAM] = destroy_team_entity_family_fn;
	destroy_table_8dba58[ENTITY_TYPE_TEAM] = kill_team_entity_fn;
}
