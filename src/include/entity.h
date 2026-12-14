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

/* the entity system (0x4ed5d0-0x4ee610); names by address except create_entity and notify_entity */
extern ENTITY *create_entity(int type, ...);
extern void notify_entity(int message, ...);
extern ENTITY *func_4eb3c0(void);
extern void func_4ed5d0(ENTITY *en, void *data);
extern void func_4ed9e0(ENTITY *en);
extern void func_4ed9f0(ENTITY *en, int n);
extern void func_4edd50(ENTITY *en, int k, void *v, int x);
extern void func_4edf10(ENTITY *en, int n);
extern void func_4ee100(ENTITY *en, int n);
extern void func_4ee3c0(int flag);
extern ENTITY *func_4ee5d0(int type);
extern void func_4ee610(ENTITY *en);

/* shared by the types' own files */
extern ENTITY *get_gameplay_entity(void);
extern ENTITY *get_timer_entity(void);
extern ENTITY *get_world_entity(void);
extern void overload_mobile_functions(int type);
extern void func_4d2180(int i, ENTITY *en);
extern void func_4d2660(int type);
extern void func_4d2800(int type);
extern void *data_8db79c;
extern int data_592174;

#endif
