/* Entity system, wo_creat.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_world_entity(ENTITY *en);

// FUNCTION: 0x4d2220
ENTITY *create_world_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x32), 0x4c, 0);
		memset(en->data, 0, 0x4c);
		set_entity_attributes(en, data);
		initialise_world_entity(en);
	}
	return en;
}

// FUNCTION: 0x4d2280
void overload_world_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_WORLD] = create_world_entity_fn;
}
