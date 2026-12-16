/* Entity system, gh_list.c: the lists of the ghost entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY GHOST_ENTITY
#define LINK_DIRECTOR_ACTIVE_SUBJECT director_active_subject_link
#define LINK_GHOST ghost_link

// FUNCTION: 0x4e24f0
void set_ghost_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4e2530
ENTITY *get_ghost_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4e2570
void set_ghost_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4e25b0
ENTITY *get_ghost_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4e25f0
void set_ghost_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4e2630
ENTITY *get_ghost_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4e2670
LIST_LINK *get_ghost_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4e26b0
void overload_ghost_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_ghost_parent;
	fn_get_entity_parent[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_ghost_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_ghost_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_ghost_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_ghost_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_ghost_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_GHOST][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_ghost_link_data;
	fn_set_entity_parent[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = set_ghost_parent;
	fn_get_entity_parent[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = get_ghost_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = set_ghost_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = get_ghost_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = set_ghost_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = get_ghost_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_GHOST][LIST_TYPE_GHOST] = get_ghost_link_data;
}
