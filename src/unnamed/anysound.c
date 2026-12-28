/* anysound.c (our name): sounds anything can make (bangs of the exhaust, hit cones), each with a ring of sound groups that are
   played in turn, one group for each player. The sample names are the original's, the other names ours.
   Original range 0x493c40-0x4941b3. */

#include <string.h>
#include <safestr.h>
#include <safemem.h>
#include <gamepool.h>
#include <soundsys.h>
#include <soundgrp.h>
#include <snd_init.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>

#define GAME_POOL_SOUND 0x43
#define MAXIMUM_SOUND_PLAYERS 2
#define MAXIMUM_CACHED_SOUND_BANKS 5
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

enum ANY_SAMPLE_TYPES
{
	ANY_SAMPLE_TYPE_INVALID,
	ANY_SAMPLE_TYPE_EXHAUST_POP1,
	ANY_SAMPLE_TYPE_EXHAUST_POP2,
	ANY_SAMPLE_TYPE_EXHAUST_POP3,
	ANY_SAMPLE_TYPE_EXHAUST_POP4,
	ANY_SAMPLE_TYPE_EXHAUST_POP5,
	ANY_SAMPLE_TYPE_BOOSTING,
	ANY_SAMPLE_TYPE_WASTE_GATE1,
	ANY_SAMPLE_TYPE_WASTE_GATE2,
	ANY_SAMPLE_TYPE_CONE1,
	ANY_SAMPLE_TYPE_CONE2,
	ANY_SAMPLE_TYPE_CONE3,
	ANY_SAMPLE_TYPE_HEAVY1,
	ANY_SAMPLE_TYPE_HEAVY2,
	ANY_SAMPLE_TYPE_LIGHT1,
	ANY_SAMPLE_TYPE_LIGHT2,
	ANY_SAMPLE_TYPE_MEDIUM1,
	ANY_SAMPLE_TYPE_MEDIUM2,
	NUM_ANY_SAMPLE_TYPES
};

/* one of a ring of sounds of the same type */
typedef struct ANY_SOUND_STRUCT
{
	SOUND_GROUP **groups;					/* one for each player */
	struct ANY_SOUND_STRUCT *next;
} ANY_SOUND;

typedef struct
{
	int number_of_players;
	int number_of_sounds[NUM_ANY_SAMPLE_TYPES];
	MEMORY_POOL pool;
	SOUND_ID samples[NUM_ANY_SAMPLE_TYPES];
	ANY_SOUND *last[NUM_ANY_SAMPLE_TYPES];
	ANY_SOUND *current[NUM_ANY_SAMPLE_TYPES];
} ANY_SOUNDS;

typedef struct
{
	int number_of_banks;
	SOUND_BANK banks[MAXIMUM_CACHED_SOUND_BANKS];
	char names[MAXIMUM_CACHED_SOUND_BANKS][SOUND_NAME_LENGTH];
} SOUND_BANK_CACHE;

void deinitialise_any_sounds(void);

char *any_sample_type_names[NUM_ANY_SAMPLE_TYPES] =
{
	"ANY_SAMPLE_TYPE_INVALID",
	"ANY_SAMPLE_TYPE_EXHAUST_POP1",
	"ANY_SAMPLE_TYPE_EXHAUST_POP2",
	"ANY_SAMPLE_TYPE_EXHAUST_POP3",
	"ANY_SAMPLE_TYPE_EXHAUST_POP4",
	"ANY_SAMPLE_TYPE_EXHAUST_POP5",
	"ANY_SAMPLE_TYPE_BOOSTING",
	"ANY_SAMPLE_TYPE_WASTE_GATE1",
	"ANY_SAMPLE_TYPE_WASTE_GATE2",
	"ANY_SAMPLE_TYPE_CONE1",
	"ANY_SAMPLE_TYPE_CONE2",
	"ANY_SAMPLE_TYPE_CONE3",
	"ANY_SAMPLE_TYPE_HEAVY1",
	"ANY_SAMPLE_TYPE_HEAVY2",
	"ANY_SAMPLE_TYPE_LIGHT1",
	"ANY_SAMPLE_TYPE_LIGHT2",
	"ANY_SAMPLE_TYPE_MEDIUM1",
	"ANY_SAMPLE_TYPE_MEDIUM2"
};

SOUND_BANK_CACHE cached_sound_banks;
ANY_SOUNDS any_sound_data;
int any_sounds_initialised;

// FUNCTION: 0x493c40
void initialise_any_sounds(int number_of_players)
{
	if (any_sounds_initialised)
		deinitialise_any_sounds();
	memset(&any_sound_data, 0, sizeof(any_sound_data));
	any_sound_data.pool = get_game_memory_pool(GAME_POOL_SOUND);
	number_of_players = CLAMP(number_of_players, 1, MAXIMUM_SOUND_PLAYERS);
	any_sound_data.number_of_players = number_of_players;
	any_sounds_initialised = 1;
}

// FUNCTION: 0x493cb0
void deinitialise_any_sounds(void)
{
	int loop;
	int type;
	ANY_SOUND *old_sound;

	for (type = ANY_SAMPLE_TYPE_INVALID + 1; type < NUM_ANY_SAMPLE_TYPES; type++)
	{
		ANY_SOUND *sound = any_sound_data.current[type];

		if (sound)
		{
			for (loop = 0; loop < any_sound_data.number_of_sounds[type]; loop++)
			{
				int player;

				for (player = 0; player < any_sound_data.number_of_players; player++)
				{
					destroy_sound_group(any_sound_data.pool, sound->groups[player]);
					sound->groups[player] = NULL;
				}

				old_sound = sound;
				sound = sound->next;
				safe_free(any_sound_data.pool, old_sound->groups);
				old_sound->groups = NULL;
				safe_free(any_sound_data.pool, old_sound);
				any_sound_data.current[type] = NULL;
			}
		}
	}

	any_sounds_initialised = 0;
}

// FUNCTION: 0x493d80
SOUND_BANK *get_cached_sound_bank(char *name)
{
	int loop;

	for (loop = 0; loop < cached_sound_banks.number_of_banks; loop++)
	{
		if (!strcmp(cached_sound_banks.names[loop], name))
			return &cached_sound_banks.banks[loop];
	}

	cached_sound_banks.banks[cached_sound_banks.number_of_banks] = load_sound_bank_file("SND", name);
	safe_sprintf(cached_sound_banks.names[cached_sound_banks.number_of_banks], SOUND_NAME_LENGTH, name);
	cached_sound_banks.number_of_banks++;
	return &cached_sound_banks.banks[cached_sound_banks.number_of_banks - 1];
}

// FUNCTION: 0x493e20
void reset_sound_bank_cache(void)
{
	memset(&cached_sound_banks, 0, sizeof(cached_sound_banks));
}

// FUNCTION: 0x493e40
void load_any_sound(int type, SOUND_BANK bank, int number_of_sounds)
{
	int loop;

	any_sound_data.samples[type] = find_sound_sample(bank, any_sample_type_names[type]);
	if (get_sound_id_valid(any_sound_data.samples[type]))
	{

		for (loop = 0; loop < number_of_sounds; loop++)
		{
			ANY_SOUND *sound = safe_malloc_aligned_memory(any_sound_data.pool, sizeof(ANY_SOUND), 0);
			int player;
			int size;

			memset(sound, 0, sizeof(ANY_SOUND));
			if (!any_sound_data.current[type])
				any_sound_data.last[type] = sound;
			sound->next = any_sound_data.current[type];
			any_sound_data.current[type] = sound;
			size = any_sound_data.number_of_players * sizeof(SOUND_GROUP *);
			sound->groups = safe_malloc_aligned_memory(any_sound_data.pool, size, 0);
			memset(sound->groups, 0, size);

			for (player = 0; player < any_sound_data.number_of_players; player++)
			{
				sound->groups[player] = create_sound_group(any_sound_data.pool, 0, 0);
				set_sound_group_listener(sound->groups[player],
					((DIRECTOR_ENTITY *)get_director_entity(get_session_entity(), player)->data)->listener);
				set_sound_instance_user_data(create_sound_instance(any_sound_data.pool, sound->groups[player], any_sound_data.samples[type]), (void *)1);
				set_sound_group_priority(sound->groups[player], 1.0f);
				set_sound_group_volume(sound->groups[player], 0.0f);
			}

			any_sound_data.last[type]->next = sound;
			any_sound_data.number_of_sounds[type]++;
		}
	}
}

// FUNCTION: 0x493fc0
void play_any_sound(int type, VECTOR *position, VECTOR *velocity, float volume)
{
	if (get_sound_id_valid(any_sound_data.samples[type]) && any_sound_data.current[type])
	{
		ANY_SOUND *sound = any_sound_data.current[type];
		int player;

		for (player = 0; player < any_sound_data.number_of_players; player++)
		{
			set_sound_group_velocity(sound->groups[player], velocity);
			set_sound_group_position(sound->groups[player], position);
			set_sound_group_balanced_volumes_from_desired_volume(sound->groups[player], volume);
			play_sound_group(sound->groups[player], 2);
		}

		any_sound_data.current[type] = any_sound_data.current[type]->next;
	}
}

// FUNCTION: 0x494070
ANY_SOUND *start_any_sound(int type)
{
	ANY_SOUND *sound = NULL;

	if (get_sound_id_valid(any_sound_data.samples[type]) && any_sound_data.current[type])
	{
		int player;

		sound = any_sound_data.current[type];

		for (player = 0; player < any_sound_data.number_of_players; player++)
		{
			set_sound_group_volume(sound->groups[player], 0.0f);
			play_sound_group(sound->groups[player], 1);
		}

		any_sound_data.current[type] = any_sound_data.current[type]->next;
	}
	return sound;
}

// FUNCTION: 0x4940f0
ANY_SOUND *update_any_sound(ANY_SOUND *sound, VECTOR *position, VECTOR *velocity, float volume)
{
	if (sound)
	{
		int player;

		for (player = 0; player < any_sound_data.number_of_players; player++)
		{
			set_sound_group_velocity(sound->groups[player], velocity);
			set_sound_group_position(sound->groups[player], position);
			set_sound_group_balanced_volumes_from_desired_volume(sound->groups[player], volume);
		}

		if (volume == 0.0f)
		{
			/* the original's mistake: this is one past the last player's group */
			stop_sound_group(sound->groups[player]);
			return NULL;
		}
		return sound;
	}
	return NULL;
}

// FUNCTION: 0x494170
ANY_SOUND *stop_any_sound(ANY_SOUND *sound)
{
	if (sound)
	{
		int player;

		for (player = 0; player < any_sound_data.number_of_players; player++)
		{
			set_sound_group_volume(sound->groups[player], 0.0f);
			stop_sound_group(sound->groups[player]);
		}
	}
	return NULL;
}
