/* \fr3\source\entity\gameplay\gameplay.c: the gameplay entity: a message list that the game rules (one set per game mode) consume
   through callbacks. Header name is ours. */
#ifndef GAMEPLAY_H
#define GAMEPLAY_H

#include <entity.h>

typedef void (*GAMEPLAY_FUNCTION)(void);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER)(ENTITY *sender);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET)(ENTITY *sender, ENTITY *target);
typedef void (*GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE)(ENTITY *sender, ENTITY *target, float force);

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
extern void set_gameplay_per_frame_function_ptr(GAMEPLAY_FUNCTION function);
extern void set_gameplay_per_obstacle_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET_AND_FORCE function);
extern void set_gameplay_per_car_collision_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
extern void set_gameplay_ai_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
extern void set_gameplay_drafting_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER_AND_TARGET function);
extern void set_gameplay_per_lap_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER function);
extern void set_gameplay_per_checkpoint_function_ptr(GAMEPLAY_FUNCTION_WITH_SENDER function);
extern GAMEPLAY_FUNCTION_WITH_SENDER get_gameplay_per_checkpoint_function_ptr(void);
extern void set_gameplay_end_race_function_ptr(GAMEPLAY_FUNCTION function);
extern void set_gameplay_end_of_messages_function_ptr(GAMEPLAY_FUNCTION function);

#endif
