/* Entity system, sc_init.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>

// FUNCTION: 0x4eb290
void initialise_sector_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset((char *)en->data + 8, 0, 12);
	set_entity_list_no_parent_on_insert_flag(1);
}
