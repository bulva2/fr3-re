/* Entity system, ca_list.c: the lists of the camera entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY CAMERA_ENTITY
#define ROOT_CAMERA_MOUNTING camera_mounting_root
#define LINK_DIRECTOR_CAMERA director_camera_link
#define LINK_DIRECTOR_CAMERA_ACTIVE director_camera_active_link
#define LINK_DIRECTOR_CAMERA_HISTORY director_camera_history_link

// FUNCTION: 0x4d3b60
void set_camera_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4d3b80
ENTITY *get_camera_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4d3bb0
void set_camera_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4d3bf0
ENTITY *get_camera_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4d3c40
void set_camera_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4d3c80
ENTITY *get_camera_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4d3cd0
void set_camera_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4d3d10
ENTITY *get_camera_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4d3d60
LIST_LINK *get_camera_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4d3db0
LIST_ROOT *get_camera_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4d3de0
void overload_camera_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_CAMERA][LIST_TYPE_CAMERA_MOUNTING] = set_camera_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_CAMERA][LIST_TYPE_CAMERA_MOUNTING] = get_camera_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_CAMERA][LIST_TYPE_CAMERA_MOUNTING] = get_camera_root_data;
	fn_set_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = set_camera_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = get_camera_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = set_camera_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = get_camera_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = set_camera_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = get_camera_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA] = get_camera_link_data;
	fn_set_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = set_camera_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_camera_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = set_camera_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_camera_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = set_camera_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_camera_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE] = get_camera_link_data;
	fn_set_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = set_camera_parent;
	fn_get_entity_parent[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_camera_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = set_camera_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_camera_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = set_camera_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_camera_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_CAMERA][LIST_TYPE_DIRECTOR_CAMERA_HISTORY] = get_camera_link_data;
}
