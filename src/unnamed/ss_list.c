/* Entity system, ss_list.c: the lists of the session entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY SESSION_ENTITY
#define ROOT_DIRECTOR director_root
#define ROOT_SESSION_CAR session_car_root
#define ROOT_SESSION_SOUND_EFFECT session_sound_effect_root
#define ROOT_SESSION_TEAM session_team_root
#define ROOT_TRACK track_root
#define LINK_SESSION session_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4ec4d0
void set_session_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4ec530
ENTITY *get_session_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4ec590
void set_session_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4ec5c0
ENTITY *get_session_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4ec600
void set_session_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4ec630
ENTITY *get_session_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4ec670
void set_session_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4ec6a0
ENTITY *get_session_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4ec6e0
LIST_LINK *get_session_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4ec720
LIST_ROOT *get_session_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4ec780
void overload_session_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_DIRECTOR] = set_session_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_DIRECTOR] = get_session_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SESSION][LIST_TYPE_DIRECTOR] = get_session_root_data;
	fn_set_entity_parent[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = set_session_parent;
	fn_get_entity_parent[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = get_session_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = set_session_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = get_session_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = set_session_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = get_session_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION] = get_session_link_data;
	fn_set_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_CAR] = set_session_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_CAR] = get_session_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_CAR] = get_session_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_SOUND_EFFECT] = set_session_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_SOUND_EFFECT] = get_session_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_SOUND_EFFECT] = get_session_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_TEAM] = set_session_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_TEAM] = get_session_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SESSION][LIST_TYPE_SESSION_TEAM] = get_session_root_data;
	fn_set_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_TRACK] = set_session_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_SESSION][LIST_TYPE_TRACK] = get_session_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_SESSION][LIST_TYPE_TRACK] = get_session_root_data;
	fn_set_entity_parent[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = set_session_parent;
	fn_get_entity_parent[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = get_session_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = set_session_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = get_session_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = set_session_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = get_session_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_SESSION][LIST_TYPE_UPDATE] = get_session_link_data;
}
