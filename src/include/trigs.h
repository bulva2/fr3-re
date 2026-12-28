/* \fr3\source\entity\trigs\trigs.c: the triggers along a track (gates, start/finish line, target points), kept in the track's trigs list
   sorted by interpolant; each car has the next one it must pass. Header name is ours. */
#ifndef TRIGS_H
#define TRIGS_H

#include <entity.h>

extern ENTITY *create_trigs_entity(int type, float interpolant, float offset, float radius, int update);
extern void destroy_trigger_entities(void);
extern void attach_first_trigger_to_cars(void);
extern void check_next_trigger(ENTITY *car_en, int force);

#endif
