/* Entity system, ob_init.c (our name, after FR2's file layout). Names from FR2's pattern. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>

// FUNCTION: 0x4d9a70
void initialise_obstacle_entity(ENTITY *en)
{
	char *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(raw + 0xa8, 0, 0x88);
	memset(raw + 0xc, 0, 0x70);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4d9ab0
void insert_obstacle_entity_into_update_list(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_OBSTACLE], 0);
	set_entity_list_no_parent_on_insert_flag(1);
}
