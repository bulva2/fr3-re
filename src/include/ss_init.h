/* \fr3\source\entity\session\ss_init.c: setting up the race session. Header name is ours. */
#ifndef SS_INIT_H
#define SS_INIT_H

#include <entity.h>

extern void initialise_session_entity(ENTITY *en);
extern void initialise_session_data(ENTITY *session_en, int number_of_players, int car_group);
extern void initialise_director_dependant_session_data(ENTITY *session_en);

#endif
