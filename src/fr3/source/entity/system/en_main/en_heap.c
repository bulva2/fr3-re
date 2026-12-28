/* \fr3\source\entity\system\en_main\en_heap.c: the array of entities and its lists of free and used ones. Names from FR2. */

#include <string.h>
#include <debug.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>

int number_of_entities = 0;
ENTITY *entities = 0;
ENTITY *first_free_entity = 0;
ENTITY *first_used_entity = 0;

int report_entities_in_use(void);

// FUNCTION: 0x4ee450
void reset_entity_heap(void)
{
	int i;

	memset(entities, 0, number_of_entities * sizeof(ENTITY));

	for (i = 0; i < number_of_entities; i++)
	{
		if (i < number_of_entities - 1)
			entities[i].succ = &entities[i + 1];
		if (i > 0)
			entities[i].pred = &entities[i - 1];
	}

	first_free_entity = entities;
	first_used_entity = 0;
}

// FUNCTION: 0x4ee4f0
void check_no_entities_in_use(void)
{
	if (report_entities_in_use())
	{
#line 66 "\fr3\source\entity\system\en_main\en_heap.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Entities still in use. Please ensure they are free'd correctly");
	}
}

// FUNCTION: 0x4ee520
int report_entities_in_use(void)
{
	if (first_used_entity)
	{
		ENTITY *en = first_used_entity;

		while (en)
			en = en->succ;

		return 1;
	}
	return 0;
}

// FUNCTION: 0x4ee550
void initialise_entity_heap(int num_entities)
{
	number_of_entities = num_entities;
	entities = safe_malloc_aligned_memory(get_game_memory_pool(0x2d), num_entities * sizeof(ENTITY), 0);
	reset_entity_heap();
}

// FUNCTION: 0x4ee580
void reinitialise_entity_heap(void)
{
	check_no_entities_in_use();
	reset_entity_heap();
}

// FUNCTION: 0x4ee590
void deinitialise_entity_heap(void)
{
	check_no_entities_in_use();
	safe_free(get_game_memory_pool(0x2d), entities);
	number_of_entities = 0;
	entities = 0;
	first_free_entity = 0;
	first_used_entity = 0;
}

// FUNCTION: 0x4ee5d0
ENTITY *get_free_entity(void)
{
	ENTITY *en = first_free_entity;

	if (en)
	{
		ENTITY *succ = en->succ;

		first_free_entity = succ;
		if (succ)
			succ->pred = 0;
		succ = first_used_entity;
		en->succ = succ;
		if (succ)
			succ->pred = en;
		first_used_entity = en;
	}
	return en;
}

// FUNCTION: 0x4ee610
void set_free_entity(ENTITY *en)
{
	ENTITY *succ;

	en->type = ENTITY_TYPE_UNKNOWN;
	en->data = 0;
	if (en->pred)
		en->pred->succ = en->succ;
	else
		first_used_entity = en->succ;
	if (en->succ)
		en->succ->pred = en->pred;
	succ = first_free_entity;
	en->succ = succ;
	if (succ)
		succ->pred = en;
	first_free_entity = en;
	en->pred = 0;
}
