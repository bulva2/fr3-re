/* \fr3\source\entity\session\ss_updt.c: updates the race session, and lets its cars go at the start. Header name is ours. */
#ifndef SS_UPDT_H
#define SS_UPDT_H

#include <entity.h>

extern void overload_session_update_functions(void);
extern void set_session_speed_limit(ENTITY *session, float value);
extern void release_session_cars(void);
extern void release_session_cars_waiting_to_start(void);
extern void start_race_from_ui(ENTITY *session);

#endif
