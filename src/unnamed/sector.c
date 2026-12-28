/* Entity system, sector.c (our name): the ten sectors a track is divided into, and which obstacles stand in each. Names are ours.
   Original range 0x4eadb0-0x4eb1b1. */

#include <stdlib.h>
#include <entity.h>
#include <ent_data.h>
#include <gamepool.h>
#include <safemem.h>

#define NUMBER_OF_SECTORS 10
#define GAME_POOL_SECTORS 0x2a
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	LIST_ROOT obstacle_root;
	int index;
	float start_interpolant;
	float stop_interpolant;
} SECTOR_DATA;

int sectors_initialised = 0;
float sector_stop_interpolants[NUMBER_OF_SECTORS] = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f, 0.9f, 1.0f };
ENTITY *sector_entities[NUMBER_OF_SECTORS];

int compare_obstacle_interpolants(const void *a, const void *b);

// FUNCTION: 0x4eadb0
void create_sector_entities(void)
{
	float start = 0.0f;
	int loop;

	for (loop = 0; loop < NUMBER_OF_SECTORS; loop++)
	{
		float stop = sector_stop_interpolants[loop];
		ENTITY *sector = create_entity(ENTITY_TYPE_SECTOR, 2);

		((SECTOR_DATA *)sector->data)->index = loop;
		start = CLAMP(start, 0.0f, 1.0f);
		stop = CLAMP(stop, 0.0f, 1.0f);
		((SECTOR_DATA *)sector->data)->start_interpolant = start;
		((SECTOR_DATA *)sector->data)->stop_interpolant = stop;
		start = stop;
		sector_entities[loop] = sector;
	}

	sectors_initialised = 1;
}

// FUNCTION: 0x4eae80
void destroy_sector_entities(void)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_SECTORS; loop++)
	{
		destroy_entity(sector_entities[loop]);
		sector_entities[loop] = 0;
	}

	sectors_initialised = 0;
}

// FUNCTION: 0x4eaeb0
ENTITY *get_sector_from_interpolant(float interpolant, int offset)
{
	int loop;

	for (loop = 0; loop < NUMBER_OF_SECTORS; loop++)
	{
		float start = ((SECTOR_DATA *)sector_entities[loop]->data)->start_interpolant;
		float stop = ((SECTOR_DATA *)sector_entities[loop]->data)->stop_interpolant;

		if (interpolant >= start && interpolant < stop)
		{
			loop += offset;
			if (loop >= NUMBER_OF_SECTORS)
				loop -= NUMBER_OF_SECTORS;
			else if (loop < 0)
				loop += NUMBER_OF_SECTORS;
			return sector_entities[loop];
		}
	}

	return 0;
}

// FUNCTION: 0x4eaf30
ENTITY *get_first_sector(void)
{
	return sector_entities[0];
}

// FUNCTION: 0x4eaf40
ENTITY *get_next_sector(ENTITY *sector)
{
	int index = ((SECTOR_DATA *)sector->data)->index + 1;

	if (index < NUMBER_OF_SECTORS)
		return sector_entities[index];
	return 0;
}

/* Moves the sectors' edges so that each has as many obstacles. All of them are in the first one when this is called. */
// FUNCTION: 0x4eaf60
void balance_obstacles_between_sectors(void)
{
	int number_of_obstacles = ((SECTOR_DATA *)sector_entities[0]->data)->obstacle_root.list_size;

	if (number_of_obstacles > NUMBER_OF_SECTORS)
	{
		ENTITY **obstacles = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_SECTORS), number_of_obstacles * sizeof(ENTITY *), 0);
		ENTITY *en;
		float obstacles_per_sector;
		float remaining;
		int loop;
		int sector;

		en = fn_get_entity_first_child[sector_entities[0]->type][LIST_TYPE_OBSTACLE](sector_entities[0], LIST_TYPE_OBSTACLE);

		for (loop = 0; en; loop++)
		{
			obstacles[loop] = en;
			en = fn_get_entity_child_succ[en->type][LIST_TYPE_OBSTACLE](en, LIST_TYPE_OBSTACLE);
		}

		qsort(obstacles, number_of_obstacles, sizeof(ENTITY *), compare_obstacle_interpolants);
		obstacles_per_sector = number_of_obstacles * 0.1f;
		remaining = obstacles_per_sector;
		sector = 0;
		((SECTOR_DATA *)sector_entities[0]->data)->start_interpolant = 0.0f;

		for (loop = 0; loop < number_of_obstacles; loop++)
		{
			delete_entity_from_parents_child_list(obstacles[loop], LIST_TYPE_OBSTACLE);
			insert_entity_into_parents_child_list(obstacles[loop], LIST_TYPE_OBSTACLE, sector_entities[sector], 0);
			remaining -= 1.0f;
			if (remaining < 0.0f)
			{
				if (sector < NUMBER_OF_SECTORS - 1)
				{
					((SECTOR_DATA *)sector_entities[sector]->data)->stop_interpolant
						= ((OBSTACLE_ENTITY *)obstacles[loop - 1]->data)->interpolant;
					((SECTOR_DATA *)sector_entities[sector + 1]->data)->start_interpolant
						= ((OBSTACLE_ENTITY *)obstacles[loop - 1]->data)->interpolant;
					sector_stop_interpolants[sector] = ((OBSTACLE_ENTITY *)obstacles[loop - 1]->data)->interpolant;
				}
				remaining += obstacles_per_sector;
				sector++;
			}
		}

		((SECTOR_DATA *)sector_entities[NUMBER_OF_SECTORS - 1]->data)->stop_interpolant = 0.999999f;
		safe_free(get_game_memory_pool(GAME_POOL_SECTORS), obstacles);
	}
	else
	{
		ENTITY *en = fn_get_entity_first_child[sector_entities[0]->type][LIST_TYPE_OBSTACLE](sector_entities[0], LIST_TYPE_OBSTACLE);

		while (en)
		{
			ENTITY *succ = fn_get_entity_child_succ[en->type][LIST_TYPE_OBSTACLE](en, LIST_TYPE_OBSTACLE);
			float interpolant = ((OBSTACLE_ENTITY *)en->data)->interpolant;
			ENTITY *sector = get_sector_from_interpolant(interpolant, 0);

			delete_entity_from_parents_child_list(en, LIST_TYPE_OBSTACLE);
			insert_entity_into_parents_child_list(en, LIST_TYPE_OBSTACLE, sector, 0);
			en = succ;
		}
	}
}

// FUNCTION: 0x4eb170
int compare_obstacle_interpolants(const void *a, const void *b)
{
	float interpolant_a = ((OBSTACLE_ENTITY *)(*(ENTITY **)a)->data)->interpolant;
	float interpolant_b = ((OBSTACLE_ENTITY *)(*(ENTITY **)b)->data)->interpolant;

	if (interpolant_a < interpolant_b)
		return -1;
	if (interpolant_a > interpolant_b)
		return 1;
	return 0;
}
