/* bonus.c: placing the bonuses on the track, counting and destroying them. Header name is ours. */
#ifndef BONUS_H
#define BONUS_H

#include <entity.h>

extern ENTITY *place_bonus_entity(int bonus_type, char *object_name, char *unused, float interpolant, float offset, int update);
extern void destroy_bonus_entities(void);
extern int get_number_of_bonus_entities(int bonus_type);

#endif
