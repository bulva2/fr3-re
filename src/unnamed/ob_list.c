/* Entity system, ob_list.c: the lists of the obstacle entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY OBSTACLE_ENTITY
#define ROOT_FRAGMENT fragment_root
#define LINK_FRAGMENT fragment_link
#define LINK_OBSTACLE obstacle_link
#define LINK_OBSTACLE_GAMEPLAY obstacle_gameplay_link

// FUNCTION: 0x4d9ae0
void set_obstacle_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4d9b00
ENTITY *get_obstacle_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4d9b30
void set_obstacle_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4d9b70
ENTITY *get_obstacle_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4d9bc0
void set_obstacle_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4d9c00
ENTITY *get_obstacle_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4d9c50
void set_obstacle_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4d9c90
ENTITY *get_obstacle_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4d9ce0
LIST_LINK *get_obstacle_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4d9d30
LIST_ROOT *get_obstacle_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4d9d60
void overload_obstacle_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = set_obstacle_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_root_data;
	fn_set_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = set_obstacle_parent;
	fn_get_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = set_obstacle_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = set_obstacle_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_OBSTACLE][LIST_TYPE_FRAGMENT] = get_obstacle_link_data;
	fn_set_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = set_obstacle_parent;
	fn_get_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = get_obstacle_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = set_obstacle_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = get_obstacle_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = set_obstacle_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = get_obstacle_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE] = get_obstacle_link_data;
	fn_set_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = set_obstacle_parent;
	fn_get_entity_parent[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_obstacle_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = set_obstacle_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_obstacle_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = set_obstacle_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_obstacle_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_OBSTACLE][LIST_TYPE_OBSTACLE_GAMEPLAY] = get_obstacle_link_data;
}
