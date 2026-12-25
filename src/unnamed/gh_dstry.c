/* Entity system, gh_dstry.c (our name, after FR2's file layout): destroying ghost cars. Names from FR2's pattern. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

extern void deinitialise_ghost_entity(ENTITY *en);

// FUNCTION: 0x4e2180
void destroy_ghost_entity_fn(ENTITY *en)
{
	void *data = en->data;

	deinitialise_ghost_entity(en);
	delete_entity_from_parents_child_list(en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	delete_entity_from_parents_child_list(en, LIST_TYPE_GHOST);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(0x26), data);
	set_free_entity(en);
}

// FUNCTION: 0x4e21d0
void destroy_ghost_records(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;
	int loop;

	for (loop = 0; loop < NUMBER_OF_GHOST_RECORDS; loop++)
	{
		safe_free(get_game_memory_pool(0x26), raw->records[loop].data_4);
		raw->records[loop].data_4 = NULL;
		safe_free(get_game_memory_pool(0x26), raw->records[loop].data_c);
		raw->records[loop].data_c = NULL;
		safe_free(get_game_memory_pool(0x26), raw->records[loop].data_10);
		raw->records[loop].data_10 = NULL;
		safe_free(get_game_memory_pool(0x26), raw->records[loop].data_0);
		raw->records[loop].data_0 = NULL;
		if (raw->records[loop].data_8)
		{
			safe_free(get_game_memory_pool(0x26), raw->records[loop].data_8);
			raw->records[loop].data_8 = NULL;
		}
		if (raw->records[loop].data_14)
		{
			safe_free(get_game_memory_pool(0x26), raw->records[loop].data_14);
			raw->records[loop].data_14 = NULL;
		}
	}
	if (raw->data_8eb8)
	{
		safe_free(get_game_memory_pool(0x26), raw->data_8eb8);
		raw->data_8eb8 = NULL;
	}
	if (raw->data_8ebc)
	{
		safe_free(get_game_memory_pool(0x26), raw->data_8ebc);
		raw->data_8ebc = NULL;
	}
	if (raw->data_8ec0)
	{
		safe_free(get_game_memory_pool(0x26), raw->data_8ec0);
		raw->data_8ec0 = NULL;
	}
	if (raw->data_8ec4)
	{
		safe_free(get_game_memory_pool(0x26), raw->data_8ec4);
		raw->data_8ec4 = NULL;
	}
	if (raw->data_8eb0[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(0x26), raw->data_8ec8[loop]);
			raw->data_8ec8[loop] = NULL;
		}
	}
	if (raw->data_8eb4[0] > 0)
	{
		for (loop = 0; loop < 4; loop++)
		{
			safe_free(get_game_memory_pool(0x26), raw->data_8ed8[loop]);
			raw->data_8ed8[loop] = NULL;
		}
	}
}

// FUNCTION: 0x4e23b0
void destroy_ghost_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4e23c0
void kill_ghost_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4e23d0
void overload_ghost_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_GHOST] = destroy_ghost_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_GHOST] = destroy_ghost_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_GHOST] = kill_ghost_entity_fn;
}
