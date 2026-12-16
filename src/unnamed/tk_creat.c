/* Entity system, tk_creat.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_track_entity(ENTITY *en);

// FUNCTION: 0x4eeff0
ENTITY *create_track_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x2f), 0x40, 0);
		memset(en->data, 0, 0x40);
		set_entity_attributes(en, data);
		initialise_track_entity(en);
	}
	return en;
}

// FUNCTION: 0x4ef050
void overload_track_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_TRACK] = create_track_entity_fn;
}
