/* \fr3\source\fader\fader.c - object faders: drive an entity's translucency in, out or in cycles.
   Original range 0x4f74c0-0x4f7904. Names from FR2 (fader.c), except find_object_fader (FR3-only, ours). */

#include <string.h>
#include <math.h>
#include <debug.h>

#define NUM_OBJECT_FADERS 15
#define FADER_MEMORY_POOL 0x33

typedef int MEMORY_POOL;

typedef enum
{
	FADE_TYPE_INVALID,
	FADE_TYPE_CYCLE,
	FADE_TYPE_IN,
	FADE_TYPE_MANUAL,
	FADE_TYPE_OUT,
	NUM_FADE_TYPES
} FADE_TYPE;

typedef struct
{
	char pad[0x74];
	float translucency;
} OBJECT_INSTANCE;

typedef struct
{
	int type;
	OBJECT_INSTANCE *object;
} ENTITY;

typedef void (*FADER_FUNCTION)(void *user_variable);

typedef struct OBJECT_FADER_STRUCT
{
	ENTITY *en;
	FADE_TYPE type;
	char in_use;
	char active;
	float fader_value;
	float fader_duration;
	float fader_cycles;
	float fader_cycle_count;
	float fader_cycle_direction;
	float fader_min;
	float fader_max;
	FADER_FUNCTION function_ptr;
	void *user_variable;
} OBJECT_FADER_STRUCT;

typedef OBJECT_FADER_STRUCT OBJECT_FADER;

#define ERROR1(fmt, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(fmt, a); }

extern void *safe_malloc_aligned_memory(MEMORY_POOL pool, int size, int align);
extern void safe_free(MEMORY_POOL pool, void *ptr);
extern MEMORY_POOL get_game_memory_pool(int pool);
extern float game_delta_time;

OBJECT_FADER *create_object_fader(void);
void destroy_object_fader(OBJECT_FADER *object_fader);
void reinitialise_object_fader(OBJECT_FADER *object_fader);
OBJECT_FADER *get_next_free_fader(void);
void set_object_fader_in_use(OBJECT_FADER *object_fader, char flag);
int get_object_fader_in_use(OBJECT_FADER *object_fader);
void set_object_fader_value(OBJECT_FADER *object_fader, float value);

OBJECT_FADER *object_fader_list[NUM_OBJECT_FADERS];

// FUNCTION: 0x4f74c0
void initialise_object_fader_system(void)
{
	int loop;

	for (loop = 0; loop < NUM_OBJECT_FADERS; loop++)
		object_fader_list[loop] = create_object_fader();
}

// FUNCTION: 0x4f74e0
void deinitialise_object_fader_system(void)
{
	int loop;

	for (loop = 0; loop < NUM_OBJECT_FADERS; loop++)
	{
		destroy_object_fader(object_fader_list[loop]);
		object_fader_list[loop] = NULL;
	}
}

// FUNCTION: 0x4f7510
OBJECT_FADER *create_object_fader(void)
{
	OBJECT_FADER *object_fader;

	object_fader = safe_malloc_aligned_memory(get_game_memory_pool(FADER_MEMORY_POOL), sizeof(OBJECT_FADER), 0);
	memset(object_fader, 0, sizeof(OBJECT_FADER));
	return object_fader;
}

// FUNCTION: 0x4f7540
void destroy_object_fader(OBJECT_FADER *object_fader)
{
	safe_free(get_game_memory_pool(FADER_MEMORY_POOL), object_fader);
}

// FUNCTION: 0x4f7560
OBJECT_FADER *assign_object_fader(ENTITY *en, FADE_TYPE type, float fader_duration, float fader_cycles,
	float fader_min, float fader_max, FADER_FUNCTION function_ptr, void *user_variable)
{
	OBJECT_FADER *object_fader;

	object_fader = get_next_free_fader();
	set_object_fader_in_use(object_fader, 1);
	object_fader->en = en;
	object_fader->type = type;
	object_fader->active = 1;
	object_fader->fader_cycle_direction = 1.0f;
	object_fader->fader_duration = fader_duration;
	object_fader->fader_cycles = fader_cycles;
	object_fader->fader_min = fader_min;
	object_fader->fader_max = fader_max;
	object_fader->function_ptr = function_ptr;
	object_fader->user_variable = user_variable;
	reinitialise_object_fader(object_fader);
	return object_fader;
}

// FUNCTION: 0x4f75c0
void release_object_fader(OBJECT_FADER *object_fader)
{
	set_object_fader_in_use(object_fader, 0);
}

// FUNCTION: 0x4f75e0
void reinitialise_object_fader(OBJECT_FADER *object_fader)
{
	switch (object_fader->type)
	{
		case FADE_TYPE_CYCLE:
		case FADE_TYPE_MANUAL:
		case FADE_TYPE_OUT:
			set_object_fader_value(object_fader, object_fader->fader_max);
			object_fader->fader_cycle_count = 0.0f;
			break;
		case FADE_TYPE_IN:
			set_object_fader_value(object_fader, object_fader->fader_min);
			object_fader->fader_cycle_count = 0.0f;
			break;
		default:
#line 198 "\fr3\source\fader\fader.c"
			ERROR1("Unknown fader type %d", object_fader->type);
			break;
	}
}

// FUNCTION: 0x4f7640
OBJECT_FADER *get_next_free_fader(void)
{
	int loop;

	for (loop = 0; loop < NUM_OBJECT_FADERS; loop++)
	{
		if (!get_object_fader_in_use(object_fader_list[loop]))
			return object_fader_list[loop];
	}
	return NULL;
}

// FUNCTION: 0x4f7670
void set_object_fader_active(OBJECT_FADER *object_fader, char flag)
{
	object_fader->active = flag;
}

// FUNCTION: 0x4f7680
int get_object_fader_active(OBJECT_FADER *object_fader)
{
	return object_fader->active;
}

// FUNCTION: 0x4f7690
void set_object_fader_in_use(OBJECT_FADER *object_fader, char flag)
{
	object_fader->in_use = flag;
}

// FUNCTION: 0x4f76a0
int get_object_fader_in_use(OBJECT_FADER *object_fader)
{
	return object_fader->in_use;
}

// FUNCTION: 0x4f76c0
void set_object_fader_value(OBJECT_FADER *object_fader, float value)
{
	float translucency;

	object_fader->fader_value = value;
	switch (object_fader->type)
	{
		case FADE_TYPE_CYCLE:
			translucency = ((float)cos((object_fader->fader_value - 1.0f) * 3.1415927f) + 1.0f) * 0.5f;
			break;
		case FADE_TYPE_IN:
		case FADE_TYPE_MANUAL:
		case FADE_TYPE_OUT:
		default:
			translucency = object_fader->fader_value;
			break;
	}
	object_fader->en->object->translucency = translucency;
}

// FUNCTION: 0x4f7730
OBJECT_FADER *find_object_fader(ENTITY *en)
{
	int loop;

	for (loop = 0; loop < NUM_OBJECT_FADERS; loop++)
	{
		if (object_fader_list[loop] && en == object_fader_list[loop]->en)
			return object_fader_list[loop];
	}
	return NULL;
}

// FUNCTION: 0x4f7770
void update_object_fader_list(void)
{
	int loop;

	for (loop = 0; loop < NUM_OBJECT_FADERS; loop++)
	{
		OBJECT_FADER *object_fader = object_fader_list[loop];
		if (object_fader && object_fader->in_use && object_fader->active)
		{
			int destroy_fader = 0;
			switch (object_fader->type)
			{
				case FADE_TYPE_CYCLE:
					object_fader->fader_value += object_fader->fader_cycles / object_fader->fader_duration
						* game_delta_time * object_fader->fader_cycle_direction;
					if (object_fader->fader_value >= object_fader->fader_max)
					{
						object_fader->fader_value = object_fader->fader_max;
						object_fader->fader_cycle_direction *= -1.0;
						object_fader->fader_cycle_count += 1.0f;
					}
					else if (object_fader->fader_value <= object_fader->fader_min)
					{
						object_fader->fader_value = object_fader->fader_min;
						object_fader->fader_cycle_direction *= -1.0;
						object_fader->fader_cycle_count += 1.0f;
					}
					if (object_fader->fader_cycle_count >= object_fader->fader_cycles)
						destroy_fader = 1;
					break;
				case FADE_TYPE_IN:
					object_fader->fader_value += game_delta_time / object_fader->fader_duration;
					if (object_fader->fader_value >= object_fader->fader_max)
						destroy_fader = 1;
					break;
				case FADE_TYPE_MANUAL:
					break;
				case FADE_TYPE_OUT:
					object_fader->fader_value -= game_delta_time / object_fader->fader_duration;
					if (object_fader->fader_value <= object_fader->fader_min)
						destroy_fader = 1;
					break;
				default:
#line 442
					ERROR1("Unknown fader type %d", object_fader->type);
					break;
			}
			object_fader->fader_value = object_fader->fader_value < 0.0f ? 0.0f
				: (object_fader->fader_value > 1.0f ? 1.0f : object_fader->fader_value);
			set_object_fader_value(object_fader, object_fader->fader_value);
			if (destroy_fader)
			{
				if (object_fader->function_ptr)
					object_fader->function_ptr(object_fader->user_variable);
				set_object_fader_in_use(object_fader, 0);
			}
		}
	}
}
