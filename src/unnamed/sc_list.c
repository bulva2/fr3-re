/* Entity system, sc_list.c: the lists of the sector entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY SECTOR_ENTITY
#define ROOT_OBSTACLE obstacle_root

// FUNCTION: 0x4eb2c0
void set_sector_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4eb2e0
ENTITY *get_sector_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4eb310
LIST_ROOT *get_sector_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4eb340
void overload_sector_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_SECTOR][LIST_TYPE_OBSTACLE] = set_sector_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SECTOR][LIST_TYPE_OBSTACLE] = get_sector_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SECTOR][LIST_TYPE_OBSTACLE] = get_sector_root_data;
}
