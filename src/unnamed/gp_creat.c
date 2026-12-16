/* Entity system, gp_creat.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_gameplay_entity(ENTITY *en);

// FUNCTION: 0x4f05f0
ENTITY *create_gameplay_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x24), 0x368, 0);
		memset(en->data, 0, 0x368);
		initialise_gameplay_entity(en);
	}
	return en;
}

// FUNCTION: 0x4f0640
void overload_gameplay_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_GAMEPLAY] = create_gameplay_entity_fn;
}
