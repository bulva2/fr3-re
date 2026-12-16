/* Entity system, tk_init.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>

// FUNCTION: 0x4ef100
void initialise_track_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset((char *)en->data + 0x38, 0, 0x8);
	insert_entity_into_parents_child_list(en, 0x17, get_session_entity(), 0);
	insert_entity_into_parents_child_list(en, 0x19, update_entity[ENTITY_SUB_TYPE_UPDATE_MISC], 0);
	set_entity_list_no_parent_on_insert_flag(1);
}
