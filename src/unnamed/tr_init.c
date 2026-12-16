/* Entity system, tr_init.c (our name, after FR2's file layout). Names from FR2's pattern. */

#include <string.h>
#include <entity.h>

// FUNCTION: 0x4efc40
void initialise_trigs_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset((char *)en->data + 0x18, 0, 0x30);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4efc70
void insert_trigs_entity_into_update_list(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_MISC], 0);
	set_entity_list_no_parent_on_insert_flag(1);
}
