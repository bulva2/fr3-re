/* ob_creat.c: creating obstacles. Header name is ours. */
#ifndef OB_CREAT_H
#define OB_CREAT_H

#include <entity.h>
#include <vector.h>

extern ENTITY *create_obstacle_entity(int sub_type, float interpolant, VECTOR *position, char *object, int update, int on_ground);
extern void overload_obstacle_create_functions(void);

#endif
