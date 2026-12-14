/* Entity system, tk_creat.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>

extern int get_game_memory_pool(int pool);
extern void *safe_malloc_aligned_memory(int pool, int size, int align);
extern ENTITY *func_4ee5d0(int type);
extern void initialise_track_entity(ENTITY *en);

// FUNCTION: 0x4efb60
ENTITY *create_track_entity_fn(int type, void *data)
{
	ENTITY *en;

	en = func_4ee5d0(type);
	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x30), 0x48, 0);
		memset(en->data, 0, 0x48);
		initialise_track_entity(en);
	}
	return en;
}

// FUNCTION: 0x4efbb0
void overload_track_create_functions(void)
{
	create_table_8db8d0[ENTITY_TYPE_TRACK] = create_track_entity_fn;
}
