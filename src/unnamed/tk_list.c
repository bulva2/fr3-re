/* Entity system, tk_list.c: the lists of the track entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY TRACK_ENTITY
#define ROOT_BONUS bonus_root
#define ROOT_MOUNTING mounting_root
#define ROOT_OBSTACLE_GAMEPLAY obstacle_gameplay_root
#define ROOT_TRIGS trigs_root
#define LINK_TRACK track_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4ef160
void set_track_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4ef1a0
ENTITY *get_track_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4ef1f0
void set_track_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4ef220
ENTITY *get_track_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4ef260
void set_track_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4ef290
ENTITY *get_track_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4ef2d0
void set_track_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4ef300
ENTITY *get_track_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4ef340
LIST_LINK *get_track_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4ef380
LIST_ROOT *get_track_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4ef3d0
void overload_track_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_BONUS] = set_track_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_BONUS] = get_track_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_TRACK][LIST_TYPE_BONUS] = get_track_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_MOUNTING] = set_track_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_MOUNTING] = get_track_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_TRACK][LIST_TYPE_MOUNTING] = get_track_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_OBSTACLE_GAMEPLAY] = set_track_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_track_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_TRACK][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_track_root_data;
	fn_set_entity_parent[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = set_track_parent;
	fn_get_entity_parent[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = get_track_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = set_track_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = get_track_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = set_track_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = get_track_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TRACK][LIST_TYPE_TRACK] = get_track_link_data;
	fn_set_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_TRIGS] = set_track_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_TRACK][LIST_TYPE_TRIGS] = get_track_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_TRACK][LIST_TYPE_TRIGS] = get_track_root_data;
	fn_set_entity_parent[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = set_track_parent;
	fn_get_entity_parent[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = get_track_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = set_track_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = get_track_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = set_track_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = get_track_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TRACK][LIST_TYPE_UPDATE] = get_track_link_data;
}
