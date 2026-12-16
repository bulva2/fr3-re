/* Object 329: original names and file unknown (names are addresses). */

#include <string.h>
#include <entity.h>

#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))

// FUNCTION: 0x4d1ea0
void initialise_update_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset((char *)en->data + 0x14, 0, 0x4);
	FIELD(en->data, 0x14, int) = 7;
	insert_entity_into_parents_child_list(en, 0x19, get_world_entity(), 0);
	set_entity_list_no_parent_on_insert_flag(1);
}
