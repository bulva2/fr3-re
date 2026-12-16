/* Entity system, dr_list.c: the lists of the driver entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY DRIVER_ENTITY
#define ROOT_CAR car_root
#define LINK_DRIVER driver_link
#define LINK_UPDATE update_link

// FUNCTION: 0x4e6480
void set_driver_first_child(ENTITY *en, LIST_TYPES type, ENTITY *first_child)
#include "../fr3/source/entity/system/en_funcs/en_list/set_frst.h"

// FUNCTION: 0x4e64a0
ENTITY *get_driver_first_child(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_frst.h"

// FUNCTION: 0x4e64d0
void set_driver_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4e6500
ENTITY *get_driver_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4e6540
void set_driver_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4e6570
ENTITY *get_driver_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4e65b0
void set_driver_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4e65e0
ENTITY *get_driver_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4e6620
LIST_LINK *get_driver_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4e6660
LIST_ROOT *get_driver_root_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_root.h"

// FUNCTION: 0x4e6690
void overload_driver_list_functions(void)
{
	fn_set_entity_first_child[ENTITY_TYPE_DRIVER][LIST_TYPE_CAR] = set_driver_first_child;
	fn_get_entity_first_child[ENTITY_TYPE_DRIVER][LIST_TYPE_CAR] = get_driver_first_child;
	fn_get_entity_root_data[ENTITY_TYPE_DRIVER][LIST_TYPE_CAR] = get_driver_root_data;
	fn_set_entity_parent[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = set_driver_parent;
	fn_get_entity_parent[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = get_driver_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = set_driver_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = get_driver_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = set_driver_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = get_driver_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_DRIVER][LIST_TYPE_DRIVER] = get_driver_link_data;
	fn_set_entity_parent[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = set_driver_parent;
	fn_get_entity_parent[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = get_driver_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = set_driver_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = get_driver_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = set_driver_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = get_driver_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_DRIVER][LIST_TYPE_UPDATE] = get_driver_link_data;
}
