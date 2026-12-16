/* Entity system, dt_list.c: the lists of the director entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY DIRECTOR_ENTITY
#define ROOT_DIRECTOR_ACTIVE_SUBJECT director_active_subject_root
#define ROOT_DIRECTOR_CAMERA director_camera_root
#define ROOT_DIRECTOR_CAMERA_ACTIVE director_camera_active_root
#define ROOT_DIRECTOR_CAMERA_HISTORY director_camera_history_root
#define ROOT_DIRECTOR_SUBJECT_HISTORY director_subject_history_root
#define LINK_DIRECTOR director_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4e4460
void set_director_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4e44c0
ENTITY *get_director_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4e4510
void set_director_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4e4540
ENTITY *get_director_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4e4580
void set_director_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4e45b0
ENTITY *get_director_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4e45f0
void set_director_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4e4620
ENTITY *get_director_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4e4660
LIST_LINK *get_director_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4e46b0
LIST_ROOT *get_director_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4e4700
void overload_director_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = set_director_parent;
	fn_get_entity_parent[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = get_director_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = set_director_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = get_director_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = set_director_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = get_director_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR] = get_director_link_data;
	fn_set_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = set_director_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_director_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT] = get_director_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA] = set_director_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA] = get_director_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA] = get_director_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = set_director_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_director_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_director_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = set_director_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_director_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_director_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = set_director_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_director_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY] = get_director_root_data;
	fn_set_entity_parent[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = set_director_parent;
	fn_get_entity_parent[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = get_director_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = set_director_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = get_director_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = set_director_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = get_director_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_DIRECTOR][LIST_TYPE_UPDATE] = get_director_link_data;
}
