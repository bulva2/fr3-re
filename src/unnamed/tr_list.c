/* Entity system, tr_list.c: the lists of the trigs entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY TRIGS_ENTITY
#define LINK_TRIGS trigs_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4efca0
void set_trigs_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4efcd0
ENTITY *get_trigs_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4efd00
void set_trigs_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4efd30
ENTITY *get_trigs_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4efd70
void set_trigs_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4efda0
ENTITY *get_trigs_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4efde0
LIST_LINK *get_trigs_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4efe10
void overload_trigs_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = set_trigs_parent;
	fn_get_entity_parent[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = get_trigs_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = set_trigs_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = get_trigs_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = set_trigs_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = get_trigs_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TRIGS][LIST_TYPE_TRIGS] = get_trigs_link_data;
	fn_set_entity_parent[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = set_trigs_parent;
	fn_get_entity_parent[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = get_trigs_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = set_trigs_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = get_trigs_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = set_trigs_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = get_trigs_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TRIGS][LIST_TYPE_UPDATE] = get_trigs_link_data;
}
