/* Entity system, cr_list.c: the lists of the car entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY CAR_ENTITY
#define ROOT_GHOST ghost_root
#define LINK_CAR car_link
#define LINK_DIRECTOR_ACTIVE_SUBJECT director_active_subject_link
#define LINK_DIRECTOR_SUBJECT_HISTORY director_subject_history_link
#define LINK_SESSION_CAR session_car_link

// FUNCTION: 0x4dfa60
void set_car_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4dfa90
ENTITY *get_car_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4dfac0
void set_car_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4dfb10
ENTITY *get_car_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4dfb70
void set_car_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4dfbc0
ENTITY *get_car_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4dfc20
void set_car_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4dfc70
ENTITY *get_car_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4dfcd0
LIST_LINK *get_car_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4dfd30
LIST_ROOT *get_car_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4dfd60
void overload_car_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = set_car_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = get_car_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = set_car_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = get_car_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = set_car_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = get_car_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAR][LIST_TYPE_CAR] = get_car_link_data;
	fn_set_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_car_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_car_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_car_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_car_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_car_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_car_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_car_link_data;
	fn_set_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = set_car_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_car_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = set_car_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_car_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = set_car_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_car_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_car_link_data;
	fn_set_entity_first_child[ENTITY_TYPE_CAR][LIST_TYPE_GHOST] = set_car_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_CAR][LIST_TYPE_GHOST] = get_car_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_CAR][LIST_TYPE_GHOST] = get_car_root_data;
	fn_set_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = set_car_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = get_car_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = set_car_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = get_car_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = set_car_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = get_car_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAR][LIST_TYPE_SESSION_CAR] = get_car_link_data;
}
