/* The game's memory pools, one per subsystem, by number. Original range 0x4f7910-0x4f7a3a. File and function names
   are ours except load_game_tag_memory_file/close_game_tag_memory_file (see file_tag.h); the pool names are the original's. */

#include <string.h>
#include <gamepool.h>
#include <mfile.h>
#include <file_tag.h>

#define NUMBER_OF_GAME_MEMORY_POOLS 75

extern int create_texture_graphic(MEMORY_POOL pool, void *a, void *b, void *c);
extern int create_texture_graphic_from_collection(MEMORY_POOL pool, void *a, void *b);
extern int construct_3d_object(MEMORY_POOL pool, void *a);
extern int destruct_3d_object(MEMORY_POOL pool, void *a, void *b, void *c);

int game_memory_pools_initialised = 0;
char *game_memory_pool_names[NUMBER_OF_GAME_MEMORY_POOLS] =
{
	"MEMORY_ID_INVALID",
	"AI",
	"AI_TRACK",
	"APP3D",
	"CAMERA",
	"DATABASE",
	"DATABASE_3D",
	"DATABASE_BRAKE",
	"DATABASE_BODY",
	"DATABASE_CAR",
	"DATABASE_CARSOUND",
	"DATABASE_COMPETITION",
	"DATABASE_CONTROL",
	"DATABASE_ENGINE",
	"DATABASE_GAME",
	"DATABASE_GEARBOX",
	"DATABASE_MATERIAL",
	"DATABASE_OVERLAY",
	"DATABASE_SETUP",
	"DATABASE_SPEECH",
	"DATABASE_TRACK",
	"DATABASE_TUNING",
	"DATABASE_TYRE",
	"DEBUG",
	"ENGINE_BASE",
	"ENGINE_MDL_EVENTS",
	"ENGINE_MDL_SOUND",
	"ENGINE_MDL_TIMING",
	"ENGINE_MDL_VISUAL",
	"ENGINE_MESSAGING",
	"ENGINE_PACKET",
	"ENTITY_BONUS",
	"ENTITY_CAMERA",
	"ENTITY_CAR",
	"ENTITY_DIRECTOR",
	"ENTITY_DRIVER",
	"ENTITY_GAMEPLAY",
	"ENTITY_GENERAL",
	"ENTITY_GHOST",
	"ENTITY_MOUNTING",
	"ENTITY_OBSTACLE",
	"ENTITY_ROADNET",
	"ENTITY_SECTOR",
	"ENTITY_SESSION",
	"ENTITY_SOUND_EFFECT",
	"ENTITY_SYSTEM",
	"ENTITY_TEAM",
	"ENTITY_TRACK",
	"ENTITY_TRIGS",
	"ENTITY_UPDATE",
	"ENTITY_WORLD",
	"FADER",
	"FONTS",
	"GAME",
	"GAMEMODE",
	"GHOST",
	"GRAPHICS",
	"HIGHSCORE",
	"JACK",
	"MODEL",
	"NETWORK",
	"OVERLAY_GRAPHICS",
	"PHYSICS",
	"REPLAY",
	"REWARD_SYSTEM",
	"SAVE",
	"SETUP",
	"SOUND",
	"TOOL",
	"TRANSLATION",
	"UI",
	"UNLOCKED",
	"UNLOCKING_SYSTEM",
	"VARMOD",
	"VIBRATION",
};
MEMORY_POOL game_memory_pools[NUMBER_OF_GAME_MEMORY_POOLS];

// FUNCTION: 0x4f7910
void initialise_game_memory_pools(void)
{
	int i;

	memset(game_memory_pools, 0, sizeof(MEMORY_POOL));
	for (i = 1; i < NUMBER_OF_GAME_MEMORY_POOLS; i++)
		game_memory_pools[i] = create_memory_pool(game_memory_pool_names[i]);
	game_memory_pools_initialised = 1;
}

// FUNCTION: 0x4f7960
void deinitialise_game_memory_pools(void)
{
	int i;

	memset(game_memory_pools, 0, sizeof(MEMORY_POOL));
	for (i = 1; i < NUMBER_OF_GAME_MEMORY_POOLS; i++)
	{
		/* NO_MEMORY_POOL */
		game_memory_pools[i].magic = 0xf;
		game_memory_pools[i].index = 0xfff;
		game_memory_pools[i].child = 0;
		game_memory_pools[i].has_children = 0;
		game_memory_pools[i].parent = 0xfff;
		game_memory_pools[i].tag = 3;
	}
	game_memory_pools_initialised = 0;
}

// FUNCTION: 0x4f79a0
MEMORY_POOL get_game_memory_pool(int pool)
{
	return game_memory_pools[pool];
}

// FUNCTION: 0x4f79b0
int create_game_texture_graphic(int pool, void *a, void *b, void *c)
{
	return create_texture_graphic(get_game_memory_pool(pool), a, b, c);
}

// FUNCTION: 0x4f79c0
int create_game_texture_graphic_from_collection(int pool, void *a, void *b)
{
	return create_texture_graphic_from_collection(get_game_memory_pool(pool), a, b);
}

// FUNCTION: 0x4f79d0
TAG_MEMORY_FILE *load_game_tag_memory_file(int pool, const char *filename, int file_type, char **application_enums,
	int number_of_enums)
{
	return load_tag_memory_file(get_game_memory_pool(pool), filename, file_type, application_enums, number_of_enums);
}

// FUNCTION: 0x4f79f0
void close_game_tag_memory_file(int pool, TAG_MEMORY_FILE *file_ptr)
{
	close_tag_memory_file(get_game_memory_pool(pool), file_ptr);
}

// FUNCTION: 0x4f7a00
MEMORY_FILE *game_memory_file_open(int pool, const char *name)
{
	return safe_memory_file_open(get_game_memory_pool(pool), name);
}

// FUNCTION: 0x4f7a10
void game_memory_file_close(int pool, MEMORY_FILE *file)
{
	safe_memory_file_close(get_game_memory_pool(pool), file);
}

// FUNCTION: 0x4f7a20
int construct_game_3d_object(int pool, void *a)
{
	return construct_3d_object(get_game_memory_pool(pool), a);
}

// FUNCTION: 0x4f7a30
int destruct_game_3d_object(int pool, void *a, void *b, void *c)
{
	return destruct_3d_object(get_game_memory_pool(pool), a, b, c);
}
