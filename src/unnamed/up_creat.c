/* update entity creation. */

#include <string.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern void initialise_update_entity(ENTITY *en);

// FUNCTION: 0x4d1d30
void create_update_entities(void)
{
	int i;

	set_update_entity(0, NULL);
	for (i = 1; i < 14; i++)
	{
		ENTITY *en = create_entity(ENTITY_TYPE_UPDATE, 2);
		FIELD(en->data, 0x14, int) = i;
		set_update_entity(i, en);
	}
	update_succ = 0;
}

// FUNCTION: 0x4d1d70
ENTITY *create_update_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x31), 0x18, 0);
		memset(en->data, 0, 0x18);
		set_entity_attributes(en, data);
		initialise_update_entity(en);
	}
	return en;
}

// FUNCTION: 0x4d1dd0
void overload_update_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_UPDATE] = create_update_entity_fn;
}
