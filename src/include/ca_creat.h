/* ca_creat.c: creating cameras. Header name is ours. */
#ifndef CA_CREAT_H
#define CA_CREAT_H

#include <ent_data.h>
#include <entity.h>

extern ENTITY *create_camera_entity(ENTITY *director, int sub_type);
extern CAMERA_SHAKE *create_camera_shake(ENTITY *en);
extern void overload_camera_create_functions(void);

#endif
