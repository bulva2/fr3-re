/* Entity system, up_list.c: the lists of the update entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY UPDATE_ENTITY
#define ROOT_UPDATE update_root
#define LINK_UPDATE update_link

// FUNCTION: 0x4d1ef0
void set_update_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4d1f10
ENTITY *get_update_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4d1f40
void set_update_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4d1f60
ENTITY *get_update_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4d1f90
void set_update_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4d1fb0
ENTITY *get_update_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4d1fe0
void set_update_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4d2000
ENTITY *get_update_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4d2030
LIST_LINK *get_update_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4d2060
LIST_ROOT *get_update_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4d2090
void overload_update_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = set_update_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_root_data;
	fn_set_entity_parent[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = set_update_parent;
	fn_get_entity_parent[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = set_update_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = set_update_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_UPDATE][LIST_TYPE_UPDATE] = get_update_link_data;
}
