/* Entity system, se_list.c: the lists of the sound effect entity. File and function names from FR2, where the functions are
   plain static set_parent() and so on; ours carry the type so match.py can tell them apart. */

#include <entity.h>
#include <ent_data.h>

#define LIST_ENTITY SOUND_EFFECT_ENTITY
#define LINK_SESSION_SOUND_EFFECT session_sound_effect_link

// FUNCTION: 0x4db6b0
void set_sound_effect_parent(ENTITY *en, LIST_TYPES type, ENTITY *parent)
#include "../fr3/source/entity/system/en_funcs/en_list/set_prnt.h"

// FUNCTION: 0x4db6d0
ENTITY *get_sound_effect_parent(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_prnt.h"

// FUNCTION: 0x4db700
void set_sound_effect_child_succ(ENTITY *en, LIST_TYPES type, ENTITY *child_succ)
#include "../fr3/source/entity/system/en_funcs/en_list/set_succ.h"

// FUNCTION: 0x4db730
ENTITY *get_sound_effect_child_succ(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_succ.h"

// FUNCTION: 0x4db760
void set_sound_effect_child_pred(ENTITY *en, LIST_TYPES type, ENTITY *child_pred)
#include "../fr3/source/entity/system/en_funcs/en_list/set_pred.h"

// FUNCTION: 0x4db790
ENTITY *get_sound_effect_child_pred(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_pred.h"

// FUNCTION: 0x4db7c0
LIST_LINK *get_sound_effect_link_data(ENTITY *en, LIST_TYPES type)
#include "../fr3/source/entity/system/en_funcs/en_list/get_link.h"

// FUNCTION: 0x4db7f0
void overload_sound_effect_list_functions(void)
{
	fn_set_entity_parent[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = set_sound_effect_parent;
	fn_get_entity_parent[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = get_sound_effect_parent;
	fn_set_entity_child_succ[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = set_sound_effect_child_succ;
	fn_get_entity_child_succ[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = get_sound_effect_child_succ;
	fn_set_entity_child_pred[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = set_sound_effect_child_pred;
	fn_get_entity_child_pred[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = get_sound_effect_child_pred;
	fn_get_entity_link_data[ENTITY_TYPE_SOUND_EFFECT][LIST_TYPE_SESSION_SOUND_EFFECT] = get_sound_effect_link_data;
}
