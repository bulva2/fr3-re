/* Entity system, mb_list.c: the lists of the mobile entities (camera, car, ghost, mounting, obstacle, sound effect). File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY MOBILE_ENTITY
#define LINK_UPDATE update_link

// FUNCTION: 0x4d2670
void set_mobile_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4d2690
ENTITY *get_mobile_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4d26c0
void set_mobile_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4d26e0
ENTITY *get_mobile_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4d2710
void set_mobile_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4d2730
ENTITY *get_mobile_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4d2760
LIST_LINK *get_mobile_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4d2790
void overload_mobile_list_functions(int type)
{
	fn_set_entity_parent[type][LIST_TYPE_UPDATE] = set_mobile_parent;
	fn_get_entity_parent[type][LIST_TYPE_UPDATE] = get_mobile_parent;
	fn_set_entity_child_succ[type][LIST_TYPE_UPDATE] = set_mobile_child_succ;
	fn_get_entity_child_succ[type][LIST_TYPE_UPDATE] = get_mobile_child_succ;
	fn_set_entity_child_pred[type][LIST_TYPE_UPDATE] = set_mobile_child_pred;
	fn_get_entity_child_pred[type][LIST_TYPE_UPDATE] = get_mobile_child_pred;
	fn_get_entity_link_data[type][LIST_TYPE_UPDATE] = get_mobile_link_data;
}
