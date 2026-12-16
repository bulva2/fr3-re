/* Entity system, en_type.c (our name): the names and data sizes of the entity types. Function and variable names
   from FR2. */

#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <gamepool.h>

char *null_entity_pointer_message = "Overloaded entity function invoked with NULL entity pointer";

ENTITY_TYPE_DATA entity_type_database[NUM_ENTITY_TYPES] =
{
	{ "ENTITY_TYPE_UNKNOWN", 0 },
	{ "ENTITY_TYPE_ALL", 0 },
	{ "ENTITY_TYPE_BONUS", sizeof(BONUS_ENTITY) },
	{ "ENTITY_TYPE_CAMERA", sizeof(CAMERA_ENTITY) },
	{ "ENTITY_TYPE_CAR", sizeof(CAR_ENTITY) },
	{ "ENTITY_TYPE_DIRECTOR", sizeof(DIRECTOR_ENTITY) },
	{ "ENTITY_TYPE_DRIVER", sizeof(DRIVER_ENTITY) },
	{ "ENTITY_TYPE_GAMEPLAY", sizeof(GAMEPLAY_ENTITY) },
	{ "ENTITY_TYPE_GHOST", sizeof(GHOST_ENTITY) },
	{ "ENTITY_TYPE_MOUNTING", sizeof(MOUNTING_ENTITY) },
	{ "ENTITY_TYPE_OBSTACLE", sizeof(OBSTACLE_ENTITY) },
	{ "ENTITY_TYPE_SECTOR", sizeof(SECTOR_ENTITY) },
	{ "ENTITY_TYPE_SESSION", sizeof(SESSION_ENTITY) },
	{ "ENTITY_TYPE_SOUND_EFFECT", sizeof(SOUND_EFFECT_ENTITY) },
	{ "ENTITY_TYPE_TEAM", sizeof(TEAM_ENTITY) },
	{ "ENTITY_TYPE_TRACK", sizeof(TRACK_ENTITY) },
	{ "ENTITY_TYPE_TRIGS", sizeof(TRIGS_ENTITY) },
	{ "ENTITY_TYPE_UPDATE", sizeof(UPDATE_ENTITY) },
	{ "ENTITY_TYPE_WORLD", sizeof(WORLD_ENTITY) }
};

char **entity_type_names;

// FUNCTION: 0x4ee920
void initialise_entity_type_names(void)
{
	int loop;

	entity_type_names = safe_malloc_aligned_memory(get_game_memory_pool(0x2d), NUM_ENTITY_TYPES * sizeof(char *) + 1, 0);
	for (loop = 0; loop < NUM_ENTITY_TYPES; loop++)
		entity_type_names[loop] = entity_type_database[loop].name;
}

// FUNCTION: 0x4ee970
void deinitialise_entity_type_names(void)
{
	safe_free(get_game_memory_pool(0x2d), entity_type_names);
}
