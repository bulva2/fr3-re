/* Entity system, up_updt.c (our name): updates the entities of one update list. Names from FR2, except update_entity_visible. */

#include <stddef.h>
#include <entity.h>

/* Which lists scan_entity_3d_objects() and visual_update_entity_3d_objects() go through. */
int update_entity_visible[NUM_ENTITY_SUB_TYPE_UPDATE] = { 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1, 1, 0, 0 };
ENTITY *update_succ = NULL;
ENTITY *update_entity[NUM_ENTITY_SUB_TYPE_UPDATE];

// FUNCTION: 0x4d2180
void set_update_entity(int list_index, ENTITY *en)
{
	update_entity[list_index] = en;
}

// FUNCTION: 0x4d2190
void update_entities(int list_index)
{
	ENTITY *en = fn_get_entity_first_child[update_entity[list_index]->type][LIST_TYPE_UPDATE](update_entity[list_index],
		LIST_TYPE_UPDATE);

	while (en)
	{
		update_succ = fn_get_entity_child_succ[en->type][LIST_TYPE_UPDATE](en, LIST_TYPE_UPDATE);
		fn_update_entity[en->type](en);
		en = update_succ;
	}

	update_succ = NULL;
}
