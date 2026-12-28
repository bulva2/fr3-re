/* ob_ents.c: the obstacles that stand along a track, those placed by its database and those a script adds. Header name is ours. */
#ifndef OB_ENTS_H
#define OB_ENTS_H

#include <entity.h>

extern void initialise_obstacle_entities(void);
extern void reset_obstacle_entities(void);
extern void destroy_obstacle_entities(void);
extern ENTITY *create_script_positioned_obstacle(char *object_name, char *unused, float interpolant, float offset, int update);
extern void destroy_script_positioned_obstacle_entities(void);

#endif
