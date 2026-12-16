/* Entity system, tm_list.c: the lists of the team entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY TEAM_ENTITY
#define ROOT_DRIVER driver_root
#define LINK_SESSION_TEAM session_team_link
#define LINK_TEAM team_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4eec10
void set_team_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4eec30
ENTITY *get_team_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4eec60
void set_team_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4eeca0
ENTITY *get_team_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4eece0
void set_team_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4eed20
ENTITY *get_team_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4eed60
void set_team_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4eeda0
ENTITY *get_team_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4eede0
LIST_LINK *get_team_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4eee20
LIST_ROOT *get_team_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4eee50
void overload_team_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_TEAM][LIST_TYPE_DRIVER] = set_team_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_TEAM][LIST_TYPE_DRIVER] = get_team_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_TEAM][LIST_TYPE_DRIVER] = get_team_root_data;
	fn_set_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = set_team_parent;
	fn_get_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = get_team_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = set_team_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = get_team_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = set_team_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = get_team_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TEAM][LIST_TYPE_SESSION_TEAM] = get_team_link_data;
	fn_set_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = set_team_parent;
	fn_get_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = get_team_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = set_team_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = get_team_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = set_team_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = get_team_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TEAM][LIST_TYPE_TEAM] = get_team_link_data;
	fn_set_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = set_team_parent;
	fn_get_entity_parent[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = get_team_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = set_team_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = get_team_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = set_team_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = get_team_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_TEAM][LIST_TYPE_UPDATE] = get_team_link_data;
}
