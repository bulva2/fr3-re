/* camera entity destruction (ca_dstry.c in FR2's layout; our file name).  */

#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern void func_4ee100(ENTITY *en, int n);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee610(ENTITY *en);
extern void func_4ed9e0(ENTITY *en);
extern void func_4ed9f0(ENTITY *en, int n);
extern void func_4d3060(ENTITY *en);

// FUNCTION: 0x4d2bf0
void destroy_camera_entity_fn(ENTITY *en)
{
	void *data;

	data = en->data;
	func_4ee100(en, 3);
	func_4edf10(en, 8);
	func_4edf10(en, 9);
	func_4edf10(en, 7);
	func_4edf10(en, 0x19);
	func_4d3060(en);
	safe_free(get_game_memory_pool(0x20), data);
	func_4ee610(en);
}

// FUNCTION: 0x4d2c60
void destroy_camera_entity_family_fn(ENTITY *en)
{
	func_4ed9f0(en, 3);
	func_4ed9e0(en);
}

// FUNCTION: 0x4d2c80
void kill_camera_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4d2c90
void overload_camera_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_CAMERA] = destroy_camera_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_CAMERA] = destroy_camera_entity_family_fn;
	destroy_table_8dba58[ENTITY_TYPE_CAMERA] = kill_camera_entity_fn;
}
