/* carsound.c (our name): the sounds of the cars. Every car has a group of engine sounds for each player who listens, and a group
   for each kind of tyre sound. The sample names are the original's, the other names ours; the local names are FR2's
   (update_car_sound_effects, which did the same in one function there).
   Original range 0x4941c0-0x495a29. */

#include <string.h>
#include <math.h>
#include <safestr.h>
#include <safemem.h>
#include <gamepool.h>
#include <soundsys.h>
#include <soundgrp.h>
#include <snd_init.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>
#include <gameflow.h>
#include <fpu.h>
#include <matrix.h>
#include <carsound.h>
#include "../fr3/source/database/db_car.h"
#include "../fr3/source/database/db_crsnd.h"
#include "../fr3/source/database/db_tyre.h"
#include "../fr3/source/database/surface.h"

#define GAME_POOL_SOUND 0x43
#define MAXIMUM_SOUND_PLAYERS 2
#define MAXIMUM_SOUND_CARS 20
#define MAXIMUM_ENGINE_SOUND_BANKS 20
#define ENGINE_SOUND_BANK_NAME_LENGTH 32
#define NUMBER_OF_WHEELS 4
#define MINIMUM_SOUND_FREQUENCY 100
#define MAXIMUM_SOUND_FREQUENCY 50000
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define CAR_DATABASE_DATA(en) ((DATABASE_CAR *)CAR_DATA(en)->car_data)
/* the gear whose speed the gearbox whine follows; one below the last (db_car.c takes number_of_gears - 1 for the top speed) */
#define WHINE_GEARING(setup) ((setup)->gearing[(setup)->number_of_gears - 2])
#define WHEEL_OBJECTS(raw, loop) ((CAR_WHEEL_OBJECTS *)&(raw)->wheel_objects[loop])
#define WHEEL_HUB(raw, loop) (WHEEL_OBJECTS(raw, loop)->hubs[WHEEL_OBJECTS(raw, loop)->number_of_hubs - 1])
#define DIRECTOR_DATA(en) ((DIRECTOR_ENTITY *)(en)->data)

enum CAR_CONTROL_TYPES
{
	CAR_CONTROL_TYPE_1 = 1,
	CAR_CONTROL_TYPE_PLAYER = 5,
	CAR_CONTROL_TYPE_6
};

/* what kind of sound an instance is, for the volume balance (get_balanced_volume_for_sound_instance) */
enum SOUND_BALANCE_TYPES
{
	SOUND_BALANCE_TYPE_ENGINE = 2,
	SOUND_BALANCE_TYPE_ENGINE_EXTRA,
	SOUND_BALANCE_TYPE_TYRE
};

/* car_crossfade_type_names in gametype.c */
enum CAR_CROSSFADE_TYPES
{
	CAR_CROSSFADE_TYPE_INVALID,
	CAR_CROSSFADE_TYPE_HIGH_LOAD_IN,
	CAR_CROSSFADE_TYPE_HIGH_LOAD_OUT,
	CAR_CROSSFADE_TYPE_LOW_LOAD_IN,
	CAR_CROSSFADE_TYPE_LOW_LOAD_OUT
};

/* the sounds a surface makes */
typedef struct
{
	int surface_type;
	int skid_sample_type;					/* INVALID: the squeaks and squeals of a road */
	int surface_sample_type;
} SURFACE_SOUND;

typedef struct
{
	ENTITY *car_en;
	SOUND_GROUP *engine_groups[MAXIMUM_SOUND_PLAYERS];
	SOUND_GROUP *tyre_groups[NUM_TYRE_SAMPLE_TYPES][MAXIMUM_SOUND_PLAYERS];
	SOUND_ID tyre_samples[NUM_TYRE_SAMPLE_TYPES];
	SOUND_ID engine_samples[NUM_ENGINE_SAMPLE_TYPES];
	SOUND_SAMPLE *engine_instances[NUM_ENGINE_SAMPLE_TYPES][MAXIMUM_SOUND_PLAYERS];
	SOUND_SAMPLE *tyre_instances[NUM_TYRE_SAMPLE_TYPES][MAXIMUM_SOUND_PLAYERS];
} CAR_SOUND;

typedef struct
{
	char engine_bank_names[MAXIMUM_ENGINE_SOUND_BANKS][SOUND_NAME_LENGTH];
	int number_of_players;
	int number_of_engine_banks;
	int number_of_cars;
	MEMORY_POOL pool;
	SOUND_BANK engine_banks[MAXIMUM_ENGINE_SOUND_BANKS];
	SOUND_BANK tyre_bank;
	SOUND_BANK generic_engine_bank;
	CAR_SOUND *cars[MAXIMUM_SOUND_CARS];
} CAR_SOUNDS;

/* A 3D object in the world; known members only. */
typedef struct
{
	char data_0[0x70];
	unsigned int visible : 1;
	unsigned int data_70_1 : 31;
} INSTANCE_3D;

/* a part of a car's model; known members only */
typedef struct
{
	char data_0[0x10];
	VECTOR position;
} OBJECT_3D_SUB_INSTANCE;

/* the parts of one corner of the car (CAR_ENTITY.wheel_objects); known members only */
typedef struct
{
	unsigned char number_of_hubs;
	unsigned char number_of_wheels;
	unsigned char number_of_suspensions;
	unsigned char number_of_supports;
	OBJECT_3D_SUB_INSTANCE **hubs;
	char data_8[0x14];
} CAR_WHEEL_OBJECTS;

/* the car model of model.c; known members only */
typedef struct
{
	char data_0[0xd4];
	float lateral_slip;
	float longitudinal_slip;
} CAR_WHEEL;

typedef struct
{
	char data_0[0xfc];
	unsigned char contact;
	CAR_WHEEL *wheel;
	char data_104[2];
	unsigned char surface_type;
	char data_107[5];
} CAR_WHEEL_POINT;

typedef struct
{
	char data_0[0x9c];
	CAR_WHEEL_POINT *wheels;
} CAR_PHYSICS;

typedef struct
{
	CAR_PHYSICS *physics;
	char data_4[0xd];
	signed char gear;
	char data_12[0x1e];
	float accelerator_position;
	float brake_position;
	float hand_brake_position;
	char data_3c[0x1c];
	float turbo_rpm;
	char data_5c[4];
	float turbo_pressure;
	char data_64[0x30];
	float engine_load;
	char data_98[0x14];
	float gearbox_rpm;
	char data_b0[0x34];
	float speed;
	float slip_streaming_effect;
} CAR_MODEL;

extern void set_linked_list_system_allowed_to_traverse_flag(int flag);
extern int get_car_model_moving(CAR_MODEL *car_model);

SURFACE_SOUND *get_surface_sound(int surface_type);
void update_car_tyre_sounds(CAR_SOUND *sound);

char *engine_sample_type_names[NUM_ENGINE_SAMPLE_TYPES] =
{
	"ENGINE_SAMPLE_TYPE_INVALID",
	"ENGINE_SAMPLE_TYPE_HIGH_LOADED",
	"ENGINE_SAMPLE_TYPE_HIGH_UNLOADED",
	"ENGINE_SAMPLE_TYPE_LOW_LOADED",
	"ENGINE_SAMPLE_TYPE_LOW_UNLOADED",
	"ENGINE_SAMPLE_TYPE_TICKOVER",
	"ENGINE_SAMPLE_TYPE_GEARBOX_WHINE",
	"ENGINE_SAMPLE_TYPE_SUPERCHARGER",
	"ENGINE_SAMPLE_TYPE_TURBO",
	"ENGINE_SAMPLE_TYPE_WIND_NOISE"
};

char *tyre_sample_type_names[NUM_TYRE_SAMPLE_TYPES] =
{
	"TYRE_SAMPLE_TYPE_INVALID",
	"TYRE_SAMPLE_TYPE_SKID_GRAVEL",
	"TYRE_SAMPLE_TYPE_SQUEAK",
	"TYRE_SAMPLE_TYPE_SQUEAL",
	"TYRE_SAMPLE_TYPE_SQUALL",
	"TYRE_SAMPLE_TYPE_SURFACE_CONCRETE",
	"TYRE_SAMPLE_TYPE_SURFACE_GRASS",
	"TYRE_SAMPLE_TYPE_SURFACE_GRAVEL",
	"TYRE_SAMPLE_TYPE_SURFACE_KERB",
	"TYRE_SAMPLE_TYPE_SURFACE_MUD",
	"TYRE_SAMPLE_TYPE_SURFACE_SAND",
	"TYRE_SAMPLE_TYPE_SURFACE_SNOW",
	"TYRE_SAMPLE_TYPE_SURFACE_TARMAC",
	"TYRE_SAMPLE_TYPE_SURFACE_WATER",
	"TYRE_SAMPLE_TYPE_SURFACE_WOOD"
};

float tyre_sample_max_volumes[NUM_TYRE_SAMPLE_TYPES] =
{
	0.0f,									/* INVALID */
	0.5f,									/* SKID_GRAVEL */
	1.0f,									/* SQUEAK */
	1.0f,									/* SQUEAL */
	1.0f,									/* SQUALL */
	0.8f,									/* SURFACE_CONCRETE */
	0.6f,									/* SURFACE_GRASS */
	0.6f,									/* SURFACE_GRAVEL */
	0.8f,									/* SURFACE_KERB */
	0.6f,									/* SURFACE_MUD */
	0.6f,									/* SURFACE_SAND */
	0.45f,									/* SURFACE_SNOW */
	0.5f,									/* SURFACE_TARMAC */
	0.7f,									/* SURFACE_WATER */
	0.7f									/* SURFACE_WOOD */
};

SURFACE_SOUND surface_sounds[NUM_TRACK_SURFACE_TYPES] =
{
	{ TRACK_SURFACE_TYPE_INVALID, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_INVALID },
	{ TRACK_SURFACE_TYPE_DIRT_ALASKA, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_MUD },
	{ TRACK_SURFACE_TYPE_GRAVEL_ALASKA, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRAVEL },
	{ TRACK_SURFACE_TYPE_SNOW_ALASKA, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_SNOW },
	{ TRACK_SURFACE_TYPE_SNOW_DRIVEABLE_ALASKA, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_SNOW },
	{ TRACK_SURFACE_TYPE_STREAM_ALASKA, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_TARMAC_ALASKA, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_WOOD_ALASKA, TYRE_SAMPLE_TYPE_SURFACE_WOOD, TYRE_SAMPLE_TYPE_SURFACE_WOOD },
	{ TRACK_SURFACE_TYPE_CONCRETE_ENGLAND, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_CONCRETE },
	{ TRACK_SURFACE_TYPE_DIRT_ENGLAND, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_MUD },
	{ TRACK_SURFACE_TYPE_GRASS_ENGLAND, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_GRASS_GRIPPY_ENGLAND, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_GRAVEL_ENGLAND, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRAVEL },
	{ TRACK_SURFACE_TYPE_LEAVES_ENGLAND, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_TARMAC_ENGLAND, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_TARMAC_MOTORWAY_ENGLAND, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_DIRT_JAPAN, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_MUD },
	{ TRACK_SURFACE_TYPE_GRASS_JAPAN, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_TARMAC_JAPAN, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_CONCRETE_OVAL, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_CONCRETE },
	{ TRACK_SURFACE_TYPE_GRASS_OVAL, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_KERB_OVAL, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_KERB },
	{ TRACK_SURFACE_TYPE_SAND_OVAL, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_SAND },
	{ TRACK_SURFACE_TYPE_TARMAC_OVAL, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_DIRT_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_MUD },
	{ TRACK_SURFACE_TYPE_GRASS_LONG_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_GRASS_SHORT_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_SAND_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_SAND },
	{ TRACK_SURFACE_TYPE_SAND_WET_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_MUD },
	{ TRACK_SURFACE_TYPE_SEA_BED_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_SEA_SHORE_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_STREAM_FAST_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_STREAM_PACIFIC, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_TARMAC_PACIFIC, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_WOOD_PACIFIC, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_WOOD },
	{ TRACK_SURFACE_TYPE_CONCRETE, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_CONCRETE },
	{ TRACK_SURFACE_TYPE_GRASS, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRASS },
	{ TRACK_SURFACE_TYPE_GRAVEL, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_GRAVEL },
	{ TRACK_SURFACE_TYPE_PAVING, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_STONE, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_CONCRETE },
	{ TRACK_SURFACE_TYPE_STREAM, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_TARMAC, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_TARMAC },
	{ TRACK_SURFACE_TYPE_WATERFALL, TYRE_SAMPLE_TYPE_SKID_GRAVEL, TYRE_SAMPLE_TYPE_SURFACE_WATER },
	{ TRACK_SURFACE_TYPE_WOOD, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_SURFACE_WOOD },
	{ TRACK_SURFACE_TYPE_UNKNOWN, TYRE_SAMPLE_TYPE_INVALID, TYRE_SAMPLE_TYPE_INVALID }
};

int car_sounds_initialised = 0;

CAR_SOUNDS car_sounds;
VECTOR car_sound_positions[MAXIMUM_SOUND_PLAYERS];			/* only ever cleared */

// FUNCTION: 0x4941c0
void initialise_car_sounds(int number_of_players)
{
	memset(&car_sounds, 0, sizeof(car_sounds));
	car_sounds.pool = get_game_memory_pool(GAME_POOL_SOUND);
	car_sounds.number_of_players = CLAMP(number_of_players, 1, MAXIMUM_SOUND_PLAYERS);
	car_sounds.tyre_bank = load_sound_bank_file("SND", "TYRES");
	car_sounds.generic_engine_bank = load_sound_bank_file("SND", "GEN_ENG");
	car_sounds_initialised = 1;
}

// FUNCTION: 0x494240
void deinitialise_car_sounds(void)
{
	destroy_car_sounds();
	memset(&car_sounds, 0, sizeof(car_sounds));
	car_sounds_initialised = 0;
}

// FUNCTION: 0x494270
void destroy_car_sounds(void)
{
	int car;

	for (car = 0; car < car_sounds.number_of_cars; car++)
	{
		CAR_SOUND *sound = car_sounds.cars[car];
		int type;
		int player;

		for (type = 0; type < NUM_TYRE_SAMPLE_TYPES; type++)
		{
			for (player = 0; player < car_sounds.number_of_players; player++)
			{
				if (sound->tyre_instances[type][player])
				{
					destroy_sound_instance(car_sounds.pool, sound->tyre_instances[type][player]);
					sound->tyre_instances[type][player] = NULL;
				}
			}
			for (player = 0; player < car_sounds.number_of_players; player++)
			{
				destroy_sound_group(car_sounds.pool, sound->tyre_groups[type][player]);
				sound->tyre_groups[type][player] = NULL;
			}
		}
		for (type = ENGINE_SAMPLE_TYPE_INVALID + 1; type < NUM_ENGINE_SAMPLE_TYPES; type++)
		{
			for (player = 0; player < car_sounds.number_of_players; player++)
			{
				if (sound->engine_instances[type][player])
				{
					destroy_sound_instance(car_sounds.pool, sound->engine_instances[type][player]);
					sound->engine_instances[type][player] = NULL;
				}
			}
		}
		for (player = 0; player < car_sounds.number_of_players; player++)
		{
			destroy_sound_group(car_sounds.pool, sound->engine_groups[player]);
			sound->engine_groups[player] = NULL;
		}
		safe_free(car_sounds.pool, sound);
		car_sounds.cars[car] = NULL;
	}
	car_sounds.number_of_cars = 0;
}

// FUNCTION: 0x494410
int get_car_sounds_initialised(void)
{
	return car_sounds_initialised;
}

// FUNCTION: 0x494430
CAR_SOUND *create_car_sounds(ENTITY *car_en)
{
	DATABASE_CAR_SOUND *car_sound_data = CAR_DATABASE_DATA(car_en)->sound;
	CAR_SOUND *sound;
	CAR_SOUND_SAMPLE *sample;
	char bank_name[ENGINE_SOUND_BANK_NAME_LENGTH];
	int bank;
	unsigned char found = 0;
	int type;
	int player;
	SOUND_LISTENER *listener;

	safe_sprintf(bank_name, ENGINE_SOUND_BANK_NAME_LENGTH, car_sound_data->bank);
	for (bank = 0; bank < car_sounds.number_of_engine_banks; bank++)
	{
		if (!stricmp(car_sounds.engine_bank_names[bank], bank_name))
		{
			found = 1;
			break;
		}
	}
	if (!found)
	{
		safe_sprintf(car_sounds.engine_bank_names[car_sounds.number_of_engine_banks], SOUND_NAME_LENGTH, bank_name);
		car_sounds.engine_banks[car_sounds.number_of_engine_banks] = load_sound_bank_file("SND", bank_name);
		bank = car_sounds.number_of_engine_banks;
		car_sounds.number_of_engine_banks++;
	}
	sound = safe_malloc_aligned_memory(car_sounds.pool, sizeof(CAR_SOUND), 0);
	memset(sound, 0, sizeof(CAR_SOUND));
	sound->car_en = car_en;
	for (type = 0; type < NUM_TYRE_SAMPLE_TYPES; type++)
	{
		SOUND_ID sample_id;

		for (player = 0; player < MAXIMUM_SOUND_PLAYERS; player++)
			sound->tyre_groups[type][player] = NULL;
		for (player = 0; player < car_sounds.number_of_players; player++)
		{
			listener = DIRECTOR_DATA(get_director_entity(get_session_entity(), player))->listener;
			sound->tyre_groups[type][player] = create_sound_group(car_sounds.pool, 0, 0);
			set_sound_group_listener(sound->tyre_groups[type][player], listener);
		}
		if (CAR_DATA(car_en)->control_type != CAR_CONTROL_TYPE_PLAYER && CAR_DATA(car_en)->control_type != CAR_CONTROL_TYPE_6 &&
			(type == TYRE_SAMPLE_TYPE_SKID_GRAVEL || type == TYRE_SAMPLE_TYPE_SQUEAK || type == TYRE_SAMPLE_TYPE_SQUEAL ||
			type == TYRE_SAMPLE_TYPE_SQUALL))
			continue;
		sample_id = find_sound_sample(car_sounds.tyre_bank, tyre_sample_type_names[type]);
		if (get_sound_id_valid(sample_id))
		{
			for (player = 0; player < MAXIMUM_SOUND_PLAYERS; player++)
				sound->tyre_instances[type][player] = NULL;
			sound->tyre_samples[type] = sample_id;
			for (player = 0; player < car_sounds.number_of_players; player++)
			{
				sound->tyre_instances[type][player] = create_sound_instance(car_sounds.pool, sound->tyre_groups[type][player],
					sample_id);
				set_sound_instance_user_data(sound->tyre_instances[type][player], (void *)SOUND_BALANCE_TYPE_TYRE);
			}
		}
		for (player = 0; player < car_sounds.number_of_players; player++)
		{
			set_sound_group_volume(sound->tyre_groups[type][player], 0.0f);
			set_sound_group_priority(sound->tyre_groups[type][player], 1.0f);
			play_sound_group(sound->tyre_groups[type][player], 1);
		}
	}
	for (player = 0; player < MAXIMUM_SOUND_PLAYERS; player++)
		sound->engine_groups[player] = NULL;
	for (player = 0; player < car_sounds.number_of_players; player++)
	{
		listener = DIRECTOR_DATA(get_director_entity(get_session_entity(), player))->listener;
		sound->engine_groups[player] = create_sound_group(car_sounds.pool, 0, 0);
		set_sound_group_volume_range(sound->engine_groups[player], 5.0f, 125.0f);
		set_sound_group_listener(sound->engine_groups[player], listener);
	}
	sample = car_sound_data->samples;
	while (sample)
	{
		int balance_type;
		SOUND_ID sample_id;

		switch (sample->type)
		{
			case ENGINE_SAMPLE_TYPE_HIGH_LOADED:
			case ENGINE_SAMPLE_TYPE_HIGH_UNLOADED:
			case ENGINE_SAMPLE_TYPE_LOW_LOADED:
			case ENGINE_SAMPLE_TYPE_LOW_UNLOADED:
			case ENGINE_SAMPLE_TYPE_TICKOVER:
				balance_type = SOUND_BALANCE_TYPE_ENGINE;
				sample_id = find_sound_sample(car_sounds.engine_banks[bank], engine_sample_type_names[sample->type]);
				break;
			default:
				balance_type = SOUND_BALANCE_TYPE_ENGINE_EXTRA;
				if (CAR_DATA(car_en)->control_type != CAR_CONTROL_TYPE_PLAYER && CAR_DATA(car_en)->control_type != CAR_CONTROL_TYPE_6)
				{
					sample = sample->next;
					continue;
				}
				sample_id = find_sound_sample(car_sounds.generic_engine_bank, engine_sample_type_names[sample->type]);
				break;
		}
		if (get_sound_id_valid(sample_id))
		{
			for (player = 0; player < MAXIMUM_SOUND_PLAYERS; player++)
				sound->engine_instances[sample->type][player] = NULL;
			sound->engine_samples[sample->type] = sample_id;
			for (player = 0; player < car_sounds.number_of_players; player++)
			{
				sound->engine_instances[sample->type][player] = create_sound_instance(car_sounds.pool, sound->engine_groups[player],
					sample_id);
				set_sound_instance_user_data(sound->engine_instances[sample->type][player], (void *)balance_type);
			}
		}
		sample = sample->next;
	}
	for (player = 0; player < car_sounds.number_of_players; player++)
	{
		set_sound_group_volume(sound->engine_groups[player], 0.0f);
		memset(&car_sound_positions[player], 0, sizeof(VECTOR));
		set_sound_group_priority(sound->engine_groups[player], 1.0f);
		play_sound_group(sound->engine_groups[player], 1);
	}
	car_sounds.cars[car_sounds.number_of_cars] = sound;
	car_sounds.number_of_cars++;
	return sound;
}

// FUNCTION: 0x494910
void update_car_sounds(void)
{
	VECTOR *velocity;
	CAR_SOUND *sound;
	ENTITY *car_en;
	CAR_MODEL *car_model;
	DATABASE_CAR_SOUND *car_sound_data;
	DATABASE_ENGINE *engine_data;
	VECTOR *position;
	CAR_SOUND_SAMPLE *sample;
	float engine_rpm;
	float speed;
	float normalised_engine_rpm;
	int player;
	float one_over_max_rpm;
	float max_speed;
	CAR_ENTITY *raw;
	INSTANCE_3D *instance;
	float normalised_gearbox_rpm;
	float engine_loading;
	float normalised_speed;
	float gearbox_rpm;
	float tickover_rpm;
	float volume;
	DATABASE_SETUP *car_setup_data;
	float scaling;
	int game_type;
	float instance_volume;
	int loop;
	int control_type;
	int type;
	float normalised_tickover_rpm;
	int i;

	if (get_gameflow_race_state() != 4)
		game_type = get_gameflow_gameplay_type();
	else
		game_type = 0;
	for (loop = 0; loop < car_sounds.number_of_cars; loop++)
	{
		sound = car_sounds.cars[loop];
		car_en = sound->car_en;
		raw = car_en->data;
		position = &raw->viewpoint.position;
		velocity = &raw->velocity;
		instance = raw->instance;
		car_model = (CAR_MODEL *)raw->car_model;
		engine_data = ((DATABASE_CAR *)raw->car_data)->engine;
		car_setup_data = ((DATABASE_CAR *)raw->car_data)->setup;
		set_linked_list_system_allowed_to_traverse_flag(1);
		car_sound_data = ((DATABASE_CAR *)raw->car_data)->sound;
		one_over_max_rpm = 1.0f / engine_data->max_rpm;
		engine_rpm = CAR_DATA(car_en)->engine_rpm;
		normalised_engine_rpm = CLAMP(engine_rpm * one_over_max_rpm, 0.0f, 1.0f);
		speed = (float)fabs(CAR_DATA(car_en)->speed);
		max_speed = CAR_DATA(car_en)->max_speed;
		normalised_speed = speed / max_speed;
		normalised_speed = CLAMP(normalised_speed, 0.0f, 1.0f);
		normalised_gearbox_rpm = CLAMP(WHINE_GEARING(car_setup_data) * car_setup_data->gearing[1] * car_model->gearbox_rpm * one_over_max_rpm,
			0.0f, 1.0f);
		gearbox_rpm = WHINE_GEARING(car_setup_data) * car_setup_data->gearing[1] * car_model->gearbox_rpm;
		engine_loading = car_model->engine_load;
		engine_loading = CLAMP(engine_loading, 0.0f, 1.0f);
		tickover_rpm = MAX(engine_rpm, engine_data->tickover_rpm);
		normalised_tickover_rpm = CLAMP(tickover_rpm * one_over_max_rpm, 0.0f, 1.0f);
		control_type = CAR_DATA(car_en)->control_type;
		sample = car_sound_data->samples;
		if (!instance->visible)
		{
			while (sample)
			{
				type = sample->type;
				if (get_sound_id_valid(sound->engine_samples[type]))
				{
					for (player = 0; player < car_sounds.number_of_players; player++)
					{
						if (sound->engine_instances[type][player])
							set_sound_instance_volume(sound->engine_instances[type][player], 0.0f);
					}
				}
				sample = sample->next;
			}
		}
		else
		{
			while (sample)
			{
				type = sample->type;
				if (get_sound_id_valid(sound->engine_samples[type]))
				{
					int rate;
					int gear;
					float crossfade;
					float hz_per_rpm;

					rate = get_system_sound_sample_default_frequency(sound->engine_samples[type]);
					volume = 0.0f;
					gear = car_model->gear;
					hz_per_rpm = (float)rate / sample->start_rpm;
					if (gear == 0)
						hz_per_rpm *= MAX(0.95f, engine_loading);
					hz_per_rpm *= sample->rpm_to_hz;
					float_to_int(hz_per_rpm * engine_rpm, &rate);
					switch (type)
					{
						case ENGINE_SAMPLE_TYPE_HIGH_LOADED:
							volume = get_car_sound_sample_volume(sample, normalised_engine_rpm);
							crossfade = calculate_crossfade_volume(engine_loading, car_sound_data->crossfade[CAR_CROSSFADE_TYPE_HIGH_LOAD_IN], 0);
							volume *= crossfade;
							float_to_int(rate * car_sound_data->engine_pitch_modifier, &rate);
							if (game_type == 4 && control_type == CAR_CONTROL_TYPE_1)
								volume = 0.0f;
							break;
						case ENGINE_SAMPLE_TYPE_HIGH_UNLOADED:
							volume = get_car_sound_sample_volume(sample, normalised_engine_rpm);
							if (game_type != 4 && control_type == CAR_CONTROL_TYPE_1)
							{
								crossfade = calculate_crossfade_volume(engine_loading, car_sound_data->crossfade[CAR_CROSSFADE_TYPE_HIGH_LOAD_OUT], 0);
								volume *= crossfade;
							}
							float_to_int(rate * car_sound_data->engine_pitch_modifier, &rate);
							break;
						case ENGINE_SAMPLE_TYPE_LOW_LOADED:
							volume = get_car_sound_sample_volume(sample, normalised_engine_rpm);
							crossfade = calculate_crossfade_volume(engine_loading, car_sound_data->crossfade[CAR_CROSSFADE_TYPE_LOW_LOAD_IN], 0);
							volume *= crossfade;
							float_to_int(rate * car_sound_data->engine_pitch_modifier, &rate);
							if (game_type == 4 && control_type == CAR_CONTROL_TYPE_1)
								volume = 0.0f;
							break;
						case ENGINE_SAMPLE_TYPE_LOW_UNLOADED:
							volume = get_car_sound_sample_volume(sample, normalised_engine_rpm);
							if (game_type != 4 && control_type == CAR_CONTROL_TYPE_1)
							{
								crossfade = calculate_crossfade_volume(engine_loading, car_sound_data->crossfade[CAR_CROSSFADE_TYPE_LOW_LOAD_OUT], 0);
								volume *= crossfade;
							}
							float_to_int(rate * car_sound_data->engine_pitch_modifier, &rate);
							break;
						case ENGINE_SAMPLE_TYPE_TICKOVER:
							float_to_int(hz_per_rpm * tickover_rpm, &rate);
							volume = get_car_sound_sample_volume(sample, normalised_tickover_rpm);
							float_to_int(rate * car_sound_data->engine_pitch_modifier, &rate);
							break;
						case ENGINE_SAMPLE_TYPE_GEARBOX_WHINE:
						{
							float hz_per_rpm = (float)rate / sample->start_rpm;

							hz_per_rpm *= sample->rpm_to_hz;
							rate = hz_per_rpm * gearbox_rpm;
							volume = get_car_sound_sample_volume(sample, normalised_gearbox_rpm) * normalised_gearbox_rpm;
							break;
						}
						case ENGINE_SAMPLE_TYPE_SUPERCHARGER:
						{
							/* source uncertain: the original copies engine_loading first, which needs a double here or a test of sample for NULL */
							double loading = engine_loading;

							volume = loading;
							scaling = 1.0f - normalised_engine_rpm;
							volume = volume * sample->max_volume * car_model->accelerator_position;
							volume *= scaling;
							break;
						}
						case ENGINE_SAMPLE_TYPE_TURBO:
						{
							float turbo_rate;

							if (engine_data->max_turbo_pressure > 0.0f)
								volume = car_model->turbo_pressure / engine_data->max_turbo_pressure;
							else
								volume = 0.0f;
							turbo_rate = car_model->turbo_rpm / 100000.0f;
							turbo_rate *= rate * 0.5f;
							rate += (int)turbo_rate;
							volume *= sample->max_volume;
							break;
						}
						case ENGINE_SAMPLE_TYPE_WIND_NOISE:
							volume = speed / max_speed;
							/* source uncertain: hz_per_rpm is reused for a factor; with each of six others tried one stack slot stays wrong */
							hz_per_rpm = 1.0f - car_model->slip_streaming_effect;
							volume *= hz_per_rpm;
							rate *= (int)(speed / 300.0f + 1.0f);
							volume *= sample->max_volume;
							break;
					}
					rate = CLAMP(rate, MINIMUM_SOUND_FREQUENCY, MAXIMUM_SOUND_FREQUENCY);
					instance_volume = CLAMP(volume, 0.0f, 1.0f);
					for (player = 0; player < car_sounds.number_of_players; player++)
					{
						if (sound->engine_instances[type][player])
						{
							instance_volume = get_balanced_volume_for_sound_instance(sound->engine_instances[type][player],
								instance_volume);
							set_sound_instance_volume(sound->engine_instances[type][player], instance_volume);
							set_sound_instance_frequency(sound->engine_instances[type][player], rate);
						}
					}
				}
				sample = sample->next;
			}
			for (i = 0; i < car_sounds.number_of_players; i++)
			{
				set_sound_group_position(sound->engine_groups[i], position);
				set_sound_group_velocity(sound->engine_groups[i], velocity);
			}
		}
		update_car_tyre_sounds(sound);
	}
}

// FUNCTION: 0x4951f0
SURFACE_SOUND *get_surface_sound(int surface_type)
{
	return &surface_sounds[surface_type];
}

// FUNCTION: 0x495210
void update_car_tyre_sounds(CAR_SOUND *sound)
{
	ENTITY *car_en;
	CAR_MODEL *car_model;
	CAR_ENTITY *raw;
	INSTANCE_3D *instance;
	VECTOR *position;
	float speed;
	DATABASE_TYRE *tyre_data;
	VECTOR *velocity;
	float normalised_speed;
	int surface_type;
	int type;
	VIEWPOINT *viewpoint;
	float max_speed;
	int player;

	car_en = sound->car_en;
	raw = car_en->data;
	car_model = (CAR_MODEL *)raw->car_model;
	tyre_data = ((DATABASE_CAR *)raw->car_data)->front_tyre;
	instance = raw->instance;
	position = &raw->viewpoint.position;
	viewpoint = &raw->viewpoint;
	velocity = &raw->velocity;
	speed = (float)fabs(raw->speed);
	max_speed = raw->max_speed;
	normalised_speed = speed / max_speed;
	normalised_speed = CLAMP(normalised_speed, 0.0f, 1.0f);
	surface_type = 0;
	if (!instance->visible)
	{
		for (type = TYRE_SAMPLE_TYPE_INVALID + 1; type < NUM_TYRE_SAMPLE_TYPES; type++)
		{
			if (get_sound_id_valid(sound->tyre_samples[type]))
			{
				for (player = 0; player < car_sounds.number_of_players; player++)
				{
					if (sound->tyre_instances[type][player])
						set_sound_instance_volume(sound->tyre_instances[type][player], 0.0f);
				}
			}
		}
	}
	else
	{
		float slip;
		VECTOR positions[NUM_TYRE_SAMPLE_TYPES];
		VECTOR wheel_positions[NUMBER_OF_WHEELS];
		float volumes[NUM_TYRE_SAMPLE_TYPES];
		int counts[NUM_TYRE_SAMPLE_TYPES];
		int rates[NUM_TYRE_SAMPLE_TYPES];
		int wheel_loop;

		for (type = 0; type < NUM_TYRE_SAMPLE_TYPES; type++)
		{
			positions[type].x = 0.0f;
			positions[type].y = 0.0f;
			positions[type].z = 0.0f;
			positions[type].w = 0.0f;
			volumes[type] = 0.0f;
			rates[type] = 0;
			counts[type] = 0;
		}
		for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
		{
			float slip_rate;

			wheel_positions[wheel_loop].x = WHEEL_HUB(raw, wheel_loop)->position.x;
			wheel_positions[wheel_loop].y = WHEEL_HUB(raw, wheel_loop)->position.y;
			wheel_positions[wheel_loop].z = WHEEL_HUB(raw, wheel_loop)->position.z;
			wheel_positions[wheel_loop].w = WHEEL_HUB(raw, wheel_loop)->position.w;
			multiply_3d_matrix_vector(&wheel_positions[wheel_loop], viewpoint, &wheel_positions[wheel_loop]);
			slip = 0.0f;
			if (car_model->physics->wheels[wheel_loop].contact)
			{
				float longitudinal_slip;

				if (car_model->accelerator_position > 0.0f || car_model->brake_position > 0.0f || car_model->hand_brake_position > 0.0f)
					longitudinal_slip = car_model->physics->wheels[wheel_loop].wheel->longitudinal_slip / 100.0f;
				else
					longitudinal_slip = 0.0f;
				slip = MAX(slip, car_model->physics->wheels[wheel_loop].wheel->lateral_slip);
				slip = MAX(slip, longitudinal_slip);
				slip = CLAMP(slip, 0.0f, 1.0f);
				surface_type = car_model->physics->wheels[wheel_loop].surface_type;
			}
			slip_rate = slip * 6000.0f;
			for (type = TYRE_SAMPLE_TYPE_INVALID + 1; type < NUM_TYRE_SAMPLE_TYPES; type++)
			{
				if (get_sound_id_valid(sound->tyre_samples[type]))
				{
					int rate = get_system_sound_sample_default_frequency(sound->tyre_samples[type]);
					float volume = 0.0f;

					if ((float)fabs(car_model->speed) > 2.0f && slip > 0.01f)
					{
						SURFACE_SOUND *surface_sound = get_surface_sound(surface_type);

						if (type == TYRE_SAMPLE_TYPE_SKID_GRAVEL || type == TYRE_SAMPLE_TYPE_SQUEAK || type == TYRE_SAMPLE_TYPE_SQUEAL ||
							type == TYRE_SAMPLE_TYPE_SQUALL)
						{
							if (type == surface_sound->skid_sample_type || !surface_sound->skid_sample_type)
							{
								volume = get_tyre_sound_value(tyre_data, type, slip) * tyre_sample_max_volumes[type];
								rate -= (int)get_tyre_sound_info(tyre_data)->volume[type];
								rate += (int)slip_rate;
							}
						}
						else if (type == surface_sound->surface_sample_type)
							volume = get_tyre_sound_value(tyre_data, type, normalised_speed) * tyre_sample_max_volumes[type];
					}
					if (volume > 0.0f)
					{
						volumes[type] += volume;
						counts[type]++;
						rates[type] = MAX(rate, rates[type]);
						rate = CLAMP(rates[type], MINIMUM_SOUND_FREQUENCY, MAXIMUM_SOUND_FREQUENCY);
						rates[type] = rate;
						positions[type].x = positions[type].x + wheel_positions[wheel_loop].x;
						positions[type].y = positions[type].y + wheel_positions[wheel_loop].y;
						positions[type].z = positions[type].z + wheel_positions[wheel_loop].z;
						positions[type].w = positions[type].w + wheel_positions[wheel_loop].w;
					}
				}
			}
		}
		for (type = TYRE_SAMPLE_TYPE_INVALID + 1; type < NUM_TYRE_SAMPLE_TYPES; type++)
		{
			if (get_sound_id_valid(sound->tyre_samples[type]))
			{
				float volume;
				int rate;

				if (counts[type] > 0)
				{
					volume = volumes[type] / counts[type];
					positions[type].x /= counts[type];
					positions[type].y /= counts[type];
					positions[type].z /= counts[type];
					positions[type].w /= counts[type];
					rate = rates[type];
					positions[type].x = positions[type].x + position->x;
					positions[type].y = positions[type].y + position->y;
					positions[type].z = positions[type].z + position->z;
					positions[type].w = positions[type].w + position->w;
				}
				else
				{
					volume = 0.0f;
					rate = 0;
					positions[type].x = 0.0f;
					positions[type].y = 0.0f;
					positions[type].z = 0.0f;
					positions[type].w = 0.0f;
				}
				if (!get_car_model_moving(car_model))
					volume = 0.0f;
				for (player = 0; player < car_sounds.number_of_players; player++)
				{
					if (sound->tyre_instances[type][player])
					{
						volume = volume * 0.5f + get_sound_instance_volume(sound->tyre_instances[type][player]) * 0.5f;
						volume = get_balanced_volume_for_sound_instance(sound->tyre_instances[type][player], volume);
						set_sound_instance_volume(sound->tyre_instances[type][player], volume);
						set_sound_instance_frequency(sound->tyre_instances[type][player], rate);
					}
					set_sound_group_position(sound->tyre_groups[type][player], &positions[type]);
					set_sound_group_velocity(sound->tyre_groups[type][player], velocity);
				}
			}
		}
	}
}
