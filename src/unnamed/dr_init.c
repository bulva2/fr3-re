/* Entity system, dr_init.c (our name, after FR2's file layout). Names from FR2's pattern. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>

// FUNCTION: 0x4e6410
void initialise_driver_entity(ENTITY *en)
{
	DRIVER_ENTITY *raw;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->reverse_time, 0, 0x20);
	insert_entity_into_parents_child_list(en, LIST_TYPE_DRIVER, raw->driver_link.parent, 0);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_DRIVER], 0);
	raw->handbrake_latch = 2;
	raw->chosen_gap = -1;
	raw->previous_chosen_gap = -1;
	set_entity_list_no_parent_on_insert_flag(1);
}
