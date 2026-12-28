/* Entity system, gh_init.c (our name, after FR2's file layout). Names from FR2's pattern. */

#include <stddef.h>
#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <matrix.h>

extern void destroy_ghost_records(ENTITY *en);
extern void destruct_game_3d_object(int pool, char *object);

// FUNCTION: 0x4e2430
void initialise_ghost_entity(ENTITY *en)
{
	GHOST_ENTITY *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->object, 0, 0x8e3c);
	memset(&raw->sub_type, 0, 0x70);
	set_4d_identity_matrix(&raw->viewpoint);
	if (raw->ghost_link.parent)
		insert_entity_into_parents_child_list(en, LIST_TYPE_GHOST, raw->ghost_link.parent, 0);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_GHOST], 0);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4e24b0
void deinitialise_ghost_entity(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;

	if (raw->object)
	{
		destruct_game_3d_object(0x26, raw->object);
		raw->object = NULL;
	}
	destroy_ghost_records(en);
}
