/* Entity system, bo_list.c: the lists of the bonus entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY BONUS_ENTITY
#define LINK_BONUS bonus_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4ed300
void set_bonus_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4ed330
ENTITY *get_bonus_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4ed360
void set_bonus_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4ed390
ENTITY *get_bonus_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4ed3d0
void set_bonus_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4ed400
ENTITY *get_bonus_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4ed440
LIST_LINK *get_bonus_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4ed470
void overload_bonus_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = set_bonus_parent;
	fn_get_entity_parent[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = get_bonus_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = set_bonus_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = get_bonus_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = set_bonus_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = get_bonus_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_BONUS][LIST_TYPE_BONUS] = get_bonus_link_data;
	fn_set_entity_parent[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = set_bonus_parent;
	fn_get_entity_parent[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = get_bonus_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = set_bonus_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = get_bonus_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = set_bonus_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = get_bonus_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_BONUS][LIST_TYPE_UPDATE] = get_bonus_link_data;
}
