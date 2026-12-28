/* ob_creat.c: creating obstacles. Header name is ours. */
#ifndef OB_CREAT_H
#define OB_CREAT_H

#include <entity.h>
#include <vector.h>
#include <inst3d.h>

extern ENTITY *create_obstacle_entity(int sub_type, float interpolant, VECTOR *position, OBJECT_3D_INSTANCE *instance, int update, int on_ground);
extern void overload_obstacle_create_functions(void);

#endif
