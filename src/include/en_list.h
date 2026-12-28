/* \fr3\source\entity\system\en_funcs\en_list.c: the lists that link entities to their parents. Header name is ours. */
#ifndef EN_LIST_H
#define EN_LIST_H

#include <entity.h>

extern int get_entity_list_size(ENTITY *en, LIST_TYPES type);
extern ENTITY *get_entity_last_child(ENTITY *parent, LIST_TYPES type);

#endif
