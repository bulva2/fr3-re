/* Creating, setting up and destroying the entities of each type (the *_init.c, *_creat.c and *_dstry.c files). Header name is ours. */
#ifndef ENT_INIT_H
#define ENT_INIT_H

#include <entity.h>

extern void destroy_director_entities(void);
extern void initialise_bonus_entity(ENTITY *en);
extern void insert_bonus_entity_into_update_list(ENTITY *en);
extern void initialise_director_entity(ENTITY *director, int player_index, int type);
extern void deinitialise_director_entity(ENTITY *director);
extern void initialise_ghost_entity(ENTITY *en);
extern void deinitialise_ghost_entity(ENTITY *en);
extern void initialise_obstacle_entity(ENTITY *en);
extern void insert_obstacle_entity_into_update_list(ENTITY *en);
extern ENTITY *create_session_entity(void);
extern void destroy_session_entity(void);
extern ENTITY *create_track_entity(void);
extern void destroy_track_entity(void);
extern void initialise_trigs_entity(ENTITY *en);
extern void insert_trigs_entity_into_update_list(ENTITY *en);
extern void create_update_entities(void);
extern void create_world_entity(void);
extern void destroy_world_entity(void);
extern void initialise_world_entity(ENTITY *en);
extern void initialise_driver_entity(ENTITY *en);
extern void initialise_gameplay_entity(ENTITY *en);
extern void initialise_sector_entity(ENTITY *en);
extern void initialise_track_entity(ENTITY *en);
extern void initialise_team_entity(ENTITY *en);
extern void destroy_team_entities(void);
extern void initialise_update_entity(ENTITY *en);

#endif
