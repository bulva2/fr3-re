/* Entity system, tk_dstry.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

// FUNCTION: 0x4ef060
void destroy_track_entity_fn(ENTITY *en)
{
	void *data = en->data;

	unlink_entity_children(en, 0x18);
	unlink_entity_children(en, 0x2);
	unlink_entity_children(en, 0xf);
	delete_entity_from_parents_child_list(en, 0x17);
	delete_entity_from_parents_child_list(en, 0x19);
	safe_free(get_game_memory_pool(0x2f), data);
	set_free_entity(en);
}

// FUNCTION: 0x4ef0c0
void overload_track_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_TRACK] = destroy_track_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_TRACK] = destroy_track_entity_fn;
	fn_kill_entity[ENTITY_TYPE_TRACK] = destroy_track_entity_fn;
}
