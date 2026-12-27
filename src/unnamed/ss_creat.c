/* Entity system, ss_creat.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

extern void initialise_session_entity(ENTITY *en);

// FUNCTION: 0x4eb430
ENTITY *create_session_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		SESSION_ENTITY *raw = safe_malloc_aligned_memory(get_game_memory_pool(0x2b), sizeof(SESSION_ENTITY), 0);

		en->data = raw;
		/* source uncertain: the test does nothing (en was just used), but it gives the original's registers */
		if (en)
			en->type = type;
		memset(raw, 0, sizeof(SESSION_ENTITY));
		initialise_session_entity(en);
	}
	return en;
}

// FUNCTION: 0x4eb480
void overload_session_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_SESSION] = create_session_entity_fn;
}
