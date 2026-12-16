/* world entity destruction (wo_dstry.c in FR2's layout; our file name).  */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4d2290
void destroy_world_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 0xd);
	unlink_entity_children(en, 0x19);
	unlink_entity_children(en, 0x12);
	unlink_entity_children(en, 0x16);
	safe_free(get_game_memory_pool(0x32), data);
	set_free_entity(en);
}

// FUNCTION: 0x4d22f0
void destroy_world_entity_family_fn(ENTITY *en)
{
	destroy_entity_children(en, 0xd);
	destroy_entity_children(en, 0x12);
	destroy_entity_children(en, 0x19);
	destroy_entity_children(en, 0x16);
	destroy_entity(en);
}

// FUNCTION: 0x4d2330
void overload_world_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_WORLD] = destroy_world_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_WORLD] = destroy_world_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_WORLD] = destroy_world_entity_fn;
}
