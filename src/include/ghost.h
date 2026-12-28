/* ghost.c: creating the ghost of a car and moving the parts of its model. Header name is ours. */
#ifndef GHOST_H
#define GHOST_H

#include <3dobjdb.h>
#include <entity.h>

extern ENTITY *create_ghost_entity(ENTITY *car_en, object_3d_id_number database_id);
extern void animate_ghost_object(ENTITY *ghost_en, float progress);
extern void destroy_session_car_ghosts(void);

#endif
