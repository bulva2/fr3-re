/* Entity system, wo_list.c: the lists of the world entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY WORLD_ENTITY
#define ROOT_GAMEPLAY gameplay_root
#define ROOT_SESSION session_root
#define ROOT_TEAM team_root
#define ROOT_UPDATE update_root

// FUNCTION: 0x4d24b0
void set_world_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4d24f0
ENTITY *get_world_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4d2540
LIST_ROOT *get_world_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4d2590
void overload_world_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_GAMEPLAY] = set_world_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_GAMEPLAY] = get_world_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_WORLD][LIST_TYPE_GAMEPLAY] = get_world_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_SESSION] = set_world_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_SESSION] = get_world_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_WORLD][LIST_TYPE_SESSION] = get_world_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_TEAM] = set_world_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_TEAM] = get_world_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_WORLD][LIST_TYPE_TEAM] = get_world_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_UPDATE] = set_world_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_WORLD][LIST_TYPE_UPDATE] = get_world_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_WORLD][LIST_TYPE_UPDATE] = get_world_root_data;
}
