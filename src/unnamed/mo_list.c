/* Entity system, mo_list.c: the lists of the mounting entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY MOUNTING_ENTITY
#define LINK_CAMERA_MOUNTING camera_mounting_link
#define LINK_MOUNTING mounting_link

// FUNCTION: 0x4d6e60
void set_mounting_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4d6ea0
ENTITY *get_mounting_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4d6ee0
void set_mounting_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4d6f20
ENTITY *get_mounting_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4d6f60
void set_mounting_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4d6fa0
ENTITY *get_mounting_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4d6fe0
LIST_LINK *get_mounting_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4d7020
void overload_mounting_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = set_mounting_parent;
	fn_get_entity_parent[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = get_mounting_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = set_mounting_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = get_mounting_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = set_mounting_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = get_mounting_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_MOUNTING][LIST_TYPE_CAMERA_MOUNTING] = get_mounting_link_data;
	fn_set_entity_parent[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = set_mounting_parent;
	fn_get_entity_parent[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = get_mounting_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = set_mounting_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = get_mounting_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = set_mounting_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = get_mounting_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_MOUNTING][LIST_TYPE_MOUNTING] = get_mounting_link_data;
}
