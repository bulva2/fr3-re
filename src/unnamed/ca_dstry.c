/* camera entity destruction (ca_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void func_4d3060(ENTITY *en);

// FUNCTION: 0x4d2bf0
void destroy_camera_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 3);
	delete_entity_from_parents_child_list(en, 8);
	delete_entity_from_parents_child_list(en, 9);
	delete_entity_from_parents_child_list(en, 7);
	delete_entity_from_parents_child_list(en, 0x19);
	func_4d3060(en);
	safe_free(get_game_memory_pool(0x20), data);
	set_free_entity(en);
}

// FUNCTION: 0x4d2c60
void destroy_camera_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, 3);
	destroy_entity(en);
}

// FUNCTION: 0x4d2c80
void kill_camera_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4d2c90
void overload_camera_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_CAMERA] = destroy_camera_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_CAMERA] = destroy_camera_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_CAMERA] = kill_camera_entity_fn;
}
