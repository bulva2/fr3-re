/* The entity system's shared declarations. Header name and layout are ours; the type names are FR2's. */
#ifndef ENTITY_H
#define ENTITY_H

/* FR2's ENTITY_TYPE with one FR3-only type inserted at 11 (its name is unknown). The names of types 0 and 1 are
   unknown too; nothing decompiled so far uses them. */
typedef enum
{
	ENTITY_TYPE_ACTION = 2,
	ENTITY_TYPE_CAMERA,
	ENTITY_TYPE_CAR,
	ENTITY_TYPE_DIRECTOR,
	ENTITY_TYPE_DRIVER,
	ENTITY_TYPE_GAMEPLAY,
	ENTITY_TYPE_GHOST,
	ENTITY_TYPE_MOUNTING,
	ENTITY_TYPE_OBSTACLE,
	ENTITY_TYPE_11,
	ENTITY_TYPE_SESSION,
	ENTITY_TYPE_SOUND_EFFECT,
	ENTITY_TYPE_TEAM,
	ENTITY_TYPE_TIMER,
	ENTITY_TYPE_TRACK,
	ENTITY_TYPE_UPDATE,
	ENTITY_TYPE_WORLD,
	NUM_ENTITY_TYPES
} ENTITY_TYPE;

typedef struct ENTITY
{
	int type;
	void *data;
} ENTITY;

typedef ENTITY *(*CREATE_ENTITY_FUNCTION)(int type, void *data);
typedef void (*DESTROY_ENTITY_FUNCTION)(ENTITY *en);
typedef void (*UPDATE_ENTITY_FUNCTION)(void);

/* Per-type function tables, indexed by ENTITY_TYPE (each overload_X_functions fills in its type's entries).
   destroy_entity_family_functions is FR2's name; the others are named by address. */
extern CREATE_ENTITY_FUNCTION create_table_8db8d0[];
extern DESTROY_ENTITY_FUNCTION destroy_table_8db9c0[];
extern DESTROY_ENTITY_FUNCTION destroy_entity_family_functions[];
extern DESTROY_ENTITY_FUNCTION destroy_table_8dba58[];
extern UPDATE_ENTITY_FUNCTION update_table_8e07f0[];

extern ENTITY *create_entity(int type, ...);

#endif
