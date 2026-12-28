/* The entity system's shared declarations. Header name and layout are ours; the type names are FR2's. */
#ifndef ENTITY_H
#define ENTITY_H

#include <stdarg.h>

/* The names of the entity and list types are the original ones, from the exe's own name tables (0x5923f8, 0x592260).
   FR3 renamed some of FR2's: BONUS was ACTION, TRACK was TIMER, TRIGS was TRACK; SECTOR is new. */
typedef enum
{
	ENTITY_TYPE_UNKNOWN,
	ENTITY_TYPE_ALL,
	ENTITY_TYPE_BONUS,
	ENTITY_TYPE_CAMERA,
	ENTITY_TYPE_CAR,
	ENTITY_TYPE_DIRECTOR,
	ENTITY_TYPE_DRIVER,
	ENTITY_TYPE_GAMEPLAY,
	ENTITY_TYPE_GHOST,
	ENTITY_TYPE_MOUNTING,
	ENTITY_TYPE_OBSTACLE,
	ENTITY_TYPE_SECTOR,
	ENTITY_TYPE_SESSION,
	ENTITY_TYPE_SOUND_EFFECT,
	ENTITY_TYPE_TEAM,
	ENTITY_TYPE_TRACK,
	ENTITY_TYPE_TRIGS,
	ENTITY_TYPE_UPDATE,
	ENTITY_TYPE_WORLD,
	NUM_ENTITY_TYPES
} ENTITY_TYPE;

/* The lists an entity can be a parent of or linked into. */
typedef enum
{
	LIST_TYPE_INVALID,
	LIST_TYPE_ALL,
	LIST_TYPE_BONUS,
	LIST_TYPE_CAMERA_MOUNTING,
	LIST_TYPE_CAR,
	LIST_TYPE_DIRECTOR,
	LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT,
	LIST_TYPE_DIRECTOR_CAMERA,
	LIST_TYPE_DIRECTOR_CAMERA_ACTIVE,
	LIST_TYPE_DIRECTOR_CAMERA_HISTORY,
	LIST_TYPE_DIRECTOR_SUBJECT_HISTORY,
	LIST_TYPE_DRIVER,
	LIST_TYPE_FRAGMENT,
	LIST_TYPE_GAMEPLAY,
	LIST_TYPE_GHOST,
	LIST_TYPE_MOUNTING,
	LIST_TYPE_OBSTACLE,
	LIST_TYPE_OBSTACLE_GAMEPLAY,
	LIST_TYPE_SESSION,
	LIST_TYPE_SESSION_CAR,
	LIST_TYPE_SESSION_SOUND_EFFECT,
	LIST_TYPE_SESSION_TEAM,
	LIST_TYPE_TEAM,
	LIST_TYPE_TRACK,
	LIST_TYPE_TRIGS,
	LIST_TYPE_UPDATE,
	NUM_LIST_TYPES
} LIST_TYPES;

typedef struct ENTITY
{
	int type;
	void *data;
	struct ENTITY *succ;
	struct ENTITY *pred;
} ENTITY;

/* A parent's end of a list, and a child's link in it. */
typedef struct
{
	ENTITY *first_child;
	int list_size;
} LIST_ROOT;

typedef struct
{
	ENTITY *parent;
	ENTITY *child_succ;
	ENTITY *child_pred;
} LIST_LINK;

typedef ENTITY *(*CREATE_ENTITY_FUNCTION)(int type, void *data);
typedef void (*DESTROY_ENTITY_FUNCTION)(ENTITY *en);
typedef void (*DRAW_ENTITY_FUNCTION)(ENTITY *en);
typedef void (*UPDATE_ENTITY_FUNCTION)(ENTITY *en);
typedef void (*SET_LIST_ENTITY_FUNCTION)(ENTITY *en, LIST_TYPES type, ENTITY *other);
typedef ENTITY *(*GET_LIST_ENTITY_FUNCTION)(ENTITY *en, LIST_TYPES type);
typedef LIST_LINK *(*GET_LIST_LINK_FUNCTION)(ENTITY *en, LIST_TYPES type);
typedef LIST_ROOT *(*GET_LIST_ROOT_FUNCTION)(ENTITY *en, LIST_TYPES type);

/* The messages entities send each other: the list functions send the LINK and UNLINK ones to both sides. FR2 names,
   except AI and 364 (the offset of its callback), which are FR3's. */
typedef enum MESSAGE_TYPES
{
	MESSAGE_TYPE_ALL,
	MESSAGE_TYPE_LINK_CHILD,
	MESSAGE_TYPE_LINK_PARENT,
	MESSAGE_TYPE_UNLINK_CHILD,
	MESSAGE_TYPE_UNLINK_PARENT,
	MESSAGE_TYPE_GAMEPLAY_END_RACE,
	MESSAGE_TYPE_GAMEPLAY_PAUSE_RACE,
	MESSAGE_TYPE_GAMEPLAY_PER_FRAME,
	MESSAGE_TYPE_GAMEPLAY_PER_LAP,
	MESSAGE_TYPE_GAMEPLAY_PER_CAR_COLLISION,
	MESSAGE_TYPE_GAMEPLAY_AI,
	MESSAGE_TYPE_GAMEPLAY_364,
	MESSAGE_TYPE_GAMEPLAY_PER_OBSTACLE_COLLISION,
	MESSAGE_TYPE_GAMEPLAY_DRAFTING,
	NUM_MESSAGE_TYPES
} message_types;

/* The lists of entities that update_entities() goes through; each has an entity of type UPDATE as its parent. */
typedef enum
{
	ENTITY_SUB_TYPE_UPDATE_INVALID,
	ENTITY_SUB_TYPE_UPDATE_BONUS,
	ENTITY_SUB_TYPE_UPDATE_CAMERA,
	ENTITY_SUB_TYPE_UPDATE_CAR,
	ENTITY_SUB_TYPE_UPDATE_DIRECTOR,
	ENTITY_SUB_TYPE_UPDATE_DRIVER,
	ENTITY_SUB_TYPE_UPDATE_GHOST,
	ENTITY_SUB_TYPE_UPDATE_MISC,
	ENTITY_SUB_TYPE_UPDATE_MOUNTING,
	ENTITY_SUB_TYPE_UPDATE_OBSTACLE,
	ENTITY_SUB_TYPE_UPDATE_ROADNET,
	ENTITY_SUB_TYPE_UPDATE_SOUND_EFFECT,
	ENTITY_SUB_TYPE_UPDATE_TEAM,
	ENTITY_SUB_TYPE_UPDATE_TRAFFIC,
	NUM_ENTITY_SUB_TYPE_UPDATE
} ENTITY_SUB_TYPE_UPDATE;

typedef int (*MESSAGE_RESPONSE_FUNCTION)(int message_type, ENTITY *receiver, ENTITY *sender, va_list *pargs);

/* The functions that respond to a message, last added first. */
typedef struct MESSAGE_RESPONSE
{
	MESSAGE_RESPONSE_FUNCTION function;
	struct MESSAGE_RESPONSE *succ;
} MESSAGE_RESPONSE;

/* An entity type's name and the size of its data. */
typedef struct
{
	char *name;
	int data_size;
} ENTITY_TYPE_DATA;

extern ENTITY_TYPE_DATA entity_type_database[NUM_ENTITY_TYPES];
extern int number_of_entities;
extern ENTITY *entities;
extern ENTITY *first_free_entity;
extern ENTITY *first_used_entity;
extern ENTITY *update_entity[NUM_ENTITY_SUB_TYPE_UPDATE];
extern int update_entity_visible[NUM_ENTITY_SUB_TYPE_UPDATE];
extern ENTITY *update_succ;

/* Per-type function tables (each overload_X_functions fills in its type's entries). FR2 names. */
extern CREATE_ENTITY_FUNCTION fn_create_entity[NUM_ENTITY_TYPES];
extern DRAW_ENTITY_FUNCTION fn_scan_entity_3d_object[NUM_ENTITY_TYPES];
extern DRAW_ENTITY_FUNCTION fn_visual_update_entity_3d_object[NUM_ENTITY_TYPES];
extern DESTROY_ENTITY_FUNCTION fn_destroy_entity[NUM_ENTITY_TYPES];
extern DESTROY_ENTITY_FUNCTION fn_destroy_entity_family[NUM_ENTITY_TYPES];
extern DESTROY_ENTITY_FUNCTION fn_kill_entity[NUM_ENTITY_TYPES];
extern UPDATE_ENTITY_FUNCTION fn_update_entity[NUM_ENTITY_TYPES];
extern SET_LIST_ENTITY_FUNCTION fn_set_entity_first_child[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_ROOT_FUNCTION fn_get_entity_root_data[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern SET_LIST_ENTITY_FUNCTION fn_set_entity_child_succ[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_ENTITY_FUNCTION fn_get_entity_first_child[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern SET_LIST_ENTITY_FUNCTION fn_set_entity_child_pred[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_ENTITY_FUNCTION fn_get_entity_child_succ[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_ENTITY_FUNCTION fn_get_entity_child_pred[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_ENTITY_FUNCTION fn_get_entity_parent[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern GET_LIST_LINK_FUNCTION fn_get_entity_link_data[NUM_ENTITY_TYPES][NUM_LIST_TYPES];
extern SET_LIST_ENTITY_FUNCTION fn_set_entity_parent[NUM_ENTITY_TYPES][NUM_LIST_TYPES];

/* the entity system (0x4ed5d0-0x4ee8c0), FR2 names */
extern void set_entity_attributes(ENTITY *en, char *pargs);
extern void initialise_entity_create_default_functions(void);
extern ENTITY *create_entity(int type, ...);
extern void initialise_entity_scan_default_functions(void);
extern void initialise_entity_visual_update_default_functions(void);
extern int get_entity_valid_3d_scan_function(ENTITY *en);
extern void initialise_entity_destroy_default_functions(void);
extern void destroy_entity(ENTITY *en);
extern void destroy_entity_children(ENTITY *en, LIST_TYPES list);
extern void initialise_list_type_names(void);
extern void deinitialise_list_type_names(void);
extern void initialise_entity_list_default_functions(void);
extern void insert_entity_into_parents_child_list(ENTITY *en, LIST_TYPES type, ENTITY *parent, ENTITY *pred);
extern void delete_entity_from_parents_child_list(ENTITY *en, LIST_TYPES type);
extern void unlink_entity_children(ENTITY *en, LIST_TYPES list);
extern ENTITY *get_entity_child_succ_circular(ENTITY *en, LIST_TYPES type);
extern void debug_fatal_invalid_list_type_function(ENTITY *en, LIST_TYPES list_type, char *file, int line);
extern void set_entity_list_no_parent_on_insert_flag(int flag);
extern void initialise_entity_update_default_functions(void);
extern void initialise_entity_heap(int num_entities);
extern void reinitialise_entity_heap(void);
extern void deinitialise_entity_heap(void);
extern ENTITY *get_free_entity(void);
extern void set_free_entity(ENTITY *en);
extern void notify_entity(int message_type, ENTITY *receiver, ENTITY *sender, ...);
extern void overload_message_response(int entity_type, int message_type, MESSAGE_RESPONSE_FUNCTION fn);
extern void initialise_entity_type_names(void);
extern void deinitialise_entity_type_names(void);

/* shared by the types' own files */
extern ENTITY *get_session_entity(void);
extern ENTITY *get_free_entity(int type);
extern ENTITY *get_gameplay_entity(void);
extern ENTITY *get_track_entity(void);
extern ENTITY *get_world_entity(void);
extern void overload_mobile_functions(int type);
extern void set_update_entity(int i, ENTITY *en);
extern void overload_mobile_entity_list_functions(int type);
extern void overload_mobile_message_responses(int type);

/* Attributes for create_entity() (en_attrs.c), each with its values; the list ends with END. */
typedef enum
{
	ENTITY_ATTR_INVALID,
	ENTITY_ATTR_CHILD_PRED,
	ENTITY_ATTR_END,
	ENTITY_ATTR_FIRST_CHILD,
	ENTITY_ATTR_PARENT,
	NUM_ENTITY_ATTRS
} ENTITY_ATTRIBUTES;

#endif
