/* Entity system, gp_list.c: the lists of the gameplay entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY GAMEPLAY_ENTITY
#define LINK_GAMEPLAY gameplay_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4f0760
void set_gameplay_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4f0790
ENTITY *get_gameplay_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4f07c0
void set_gameplay_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4f07f0
ENTITY *get_gameplay_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4f0830
void set_gameplay_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4f0860
ENTITY *get_gameplay_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4f08a0
LIST_LINK *get_gameplay_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4f08d0
void overload_gameplay_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = set_gameplay_parent;
	fn_get_entity_parent[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = get_gameplay_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = set_gameplay_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = get_gameplay_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = set_gameplay_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = get_gameplay_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_GAMEPLAY] = get_gameplay_link_data;
	fn_set_entity_parent[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = set_gameplay_parent;
	fn_get_entity_parent[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = get_gameplay_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = set_gameplay_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = get_gameplay_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = set_gameplay_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = get_gameplay_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_GAMEPLAY][LIST_TYPE_UPDATE] = get_gameplay_link_data;
}
