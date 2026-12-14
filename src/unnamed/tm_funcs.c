/* Entity system, tm_funcs.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <stddef.h>

typedef struct { int type; void *data; } ENTITY;
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern int get_game_memory_pool(int pool);
extern void safe_free(int pool, void *ptr);
extern char (*data_8e10a0)[64];
extern void overload_team_create_functions(void);
extern void overload_team_destroy_functions(void);
extern void func_4eee50(void);
extern void overload_team_update_functions(void);

// FUNCTION: 0x4eeb20
void func_4eeb20(void)
{
}

// FUNCTION: 0x4eeb30
void func_4eeb30(void)
{
	safe_free(get_game_memory_pool(0x2e), data_8e10a0);
	data_8e10a0 = NULL;
}

// FUNCTION: 0x4eeb50
void *func_4eeb50(ENTITY *en)
{
	return data_8e10a0[FIELD(en->data, 0x2c, int)];
}

// FUNCTION: 0x4eeb70
void *func_4eeb70(ENTITY *en)
{
	return func_4eeb50(en);
}

// FUNCTION: 0x4eeb80
void overload_team_functions(void)
{
	overload_team_create_functions();
	overload_team_destroy_functions();
	func_4eee50();
	overload_team_update_functions();
}
