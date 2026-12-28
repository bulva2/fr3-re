/* \fr3\source\entity\gameplay\gameplay.c: the gameplay entity: a message list that the game rules (one set per game mode) consume
   through callbacks. Header name is ours. */
#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include <entity.h>

extern void create_gameplay_entity(void);
extern void destroy_gameplay_entity(void);
extern void initialise_gameplay_system(int game_type);
extern void deinitialise_gameplay_system(void);
extern void add_to_gameplay_message_list(message_types message_type, ENTITY *sender, ENTITY *target, float force);
extern void sort_gameplay_message_list(void);
extern void call_gameplay_end_race_function(void);
extern void process_gameplay_message_list(void);
extern void set_all_gameplay_function_ptrs_to_null(void);
extern void notify_gameplay_entity_to_end_race(void);

#endif
