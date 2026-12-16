/* Entity system, bo_creat.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_bonus_entity(ENTITY *en);

// FUNCTION: 0x4ed150
ENTITY *create_bonus_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x1f), 0x88, 0);
		memset(en->data, 0, 0x88);
		initialise_bonus_entity(en);
	}
	return en;
}

// FUNCTION: 0x4ed1a0
void overload_bonus_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_BONUS] = create_bonus_entity_fn;
}
