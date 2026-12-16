/* \fr3\source\entity\people\driver\driver.c. Header name is ours. */
#ifndef DRIVER_H
#define DRIVER_H

#include <entity.h>

typedef struct PARTICIPANT_STRUCT PARTICIPANT;

extern ENTITY *create_driver_entity(ENTITY *team, int player_index, PARTICIPANT *participant);
extern void destroy_driver_entities(void);

#endif
