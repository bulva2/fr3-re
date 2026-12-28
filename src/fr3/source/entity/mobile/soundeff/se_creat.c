/* \fr3\source\entity\mobile\soundeff\se_creat.c: creating the sounds of a track. Function names are ours. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <soundsys.h>
#include <soundeff.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))

// FUNCTION: 0x4dae70
ENTITY *create_sound_effect_entity(ENTITY *parent, int sub_type)
{
	ENTITY *en = create_entity(ENTITY_TYPE_SOUND_EFFECT, ENTITY_ATTR_PARENT, LIST_TYPE_SESSION_SOUND_EFFECT, parent,
		ENTITY_ATTR_END);

	if (!initialise_sound_effect_entity(en, sub_type))
	{
		destroy_entity(en);
		en = NULL;
	}
	return en;
}

// FUNCTION: 0x4daeb0
ENTITY *create_sound_effect_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x2c), sizeof(SOUND_EFFECT_ENTITY), 0);
		memset(en->data, 0, sizeof(SOUND_EFFECT_ENTITY));
		set_entity_attributes(en, data);
	}
	return en;
}

// FUNCTION: 0x4daf10
void create_sound_effect_list(ENTITY *en)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;
	LINKED_LIST *list = NULL;
	char name[32];

	safe_sprintf(name, sizeof(name), "Sound Effect List %d", sub_type);
	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			list = create_linked_list(name, sizeof(REVERB_RANGE), NULL, 1, 0, 0, 0);
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			list = create_linked_list(name, sizeof(SOUND_EFFECT_SAMPLE), NULL, 1, 0, 0, 0);
			break;
		default:
#line 167 "\fr3\source\entity\mobile\soundeff\se_creat.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Sub Type %d", sub_type);
			break;
	}

	((SOUND_EFFECT_ENTITY *)en->data)->sound_list = list;
}

// FUNCTION: 0x4dafc0
SOUND_EFFECT_SAMPLE *create_animated_sound(ENTITY *en, SOUND_ID *sound, float volume, float volume_fade_start_distance,
	float volume_fade_end_distance, int object_index)
{
	SOUND_EFFECT_SAMPLE *sample = create_sound_effect_sample(en, sound, 0, volume, volume_fade_start_distance,
		volume_fade_end_distance, STATIC_SOUND_PLAY_LOOPING);

	sample->animated_sound = safe_malloc_aligned_memory(get_game_memory_pool(0x2c), sizeof(ANIMATED_SOUND), 0);
	sample->animated_sound->object_index = object_index;
	return sample;
}

// FUNCTION: 0x4db000
SOUND_EFFECT_SAMPLE *create_static_sound(ENTITY *en, SOUND_ID *sound, int data_10, VECTOR *position, float interpolant,
	float volume, float volume_fade_start_distance, float volume_fade_end_distance, int play_type, int lap_play_type,
	int number_of_laps)
{
	SOUND_EFFECT_SAMPLE *sample = create_sound_effect_sample(en, sound, data_10, volume, volume_fade_start_distance,
		volume_fade_end_distance, play_type);

	sample->static_sound = safe_malloc_aligned_memory(get_game_memory_pool(0x2c), sizeof(STATIC_SOUND), 0);
	sample->static_sound->position.x = position->x;
	sample->static_sound->position.y = position->y;
	sample->static_sound->position.z = position->z;
	sample->static_sound->position.w = position->w;
	sample->static_sound->interpolant = interpolant;
	sample->static_sound->lap_play_type = lap_play_type;
	sample->static_sound->number_of_laps = number_of_laps;
	sample->static_sound->play_type = play_type;
	return sample;
}

// FUNCTION: 0x4db080
SOUND_EFFECT_SAMPLE *create_sound_effect_sample(ENTITY *en, SOUND_ID *sound, int data_10, float volume,
	float volume_fade_start_distance, float volume_fade_end_distance, int play_type)
{
	LINKED_LIST *list = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list;
	LINKED_LIST_ELEMENT *element = create_linked_list_element(list, 0, 0, 0);
	SOUND_EFFECT_SAMPLE *sample;

	insert_linked_list_element_into_linked_list(element, list, NULL);
	sample = (SOUND_EFFECT_SAMPLE *)(element + 1);
	sample->sound = *sound;
	sample->animated_sound = NULL;
	sample->static_sound = NULL;
	sample->data_10 = data_10;
	sample->volume = volume;
	sample->volume_fade_start_distance = volume_fade_start_distance;
	sample->volume_fade_end_distance = volume_fade_end_distance;
	sample->triggered = 0;
	create_sound_effect_sample_groups(en, sample);
	return sample;
}

// FUNCTION: 0x4db100
void create_sound_effect_sample_groups(ENTITY *en, SOUND_EFFECT_SAMPLE *sample)
{
	ENTITY *session = fn_get_entity_parent[en->type][LIST_TYPE_SESSION_SOUND_EFFECT](en, LIST_TYPE_SESSION_SOUND_EFFECT);
	int number_of_listeners = ((SESSION_ENTITY *)session->data)->number_of_players;
	int loop;

	number_of_listeners = MAX(number_of_listeners, 1);

	for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
	{
		if (loop < number_of_listeners)
		{
			ENTITY *director = get_director_entity(session, loop);

			sample->groups[loop] = create_sound_effect_sample_group(en, director, sample, loop);
			sample->instances[loop] = create_sound_effect_sample_instance(en, sample, loop);
		}
		else
		{
			sample->groups[loop] = NULL;
			sample->instances[loop] = NULL;
		}
	}
}

// FUNCTION: 0x4db1a0
SOUND_GROUP *create_sound_effect_sample_group(ENTITY *en, ENTITY *director, SOUND_EFFECT_SAMPLE *sample, int listener)
{
	SOUND_GROUP *group = create_sound_group(get_game_memory_pool(0x2c), 0, 0);

	set_sound_group_listener(group, ((DIRECTOR_ENTITY *)director->data)->listener);
	set_sound_group_volume(group, sample->volume);
	set_sound_group_priority(group, 1.0f);
	return group;
}

// FUNCTION: 0x4db1f0
SOUND_SAMPLE *create_sound_effect_sample_instance(ENTITY *en, SOUND_EFFECT_SAMPLE *sample, int listener)
{
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	SOUND_SAMPLE *instance;

	get_sound_id_valid(sample->sound);
	instance = create_sound_instance(pool, sample->groups[listener], sample->sound);
	switch (((SOUND_EFFECT_ENTITY *)en->data)->sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			set_sound_instance_user_data(instance, (void *)5);
			break;
		default:
			set_sound_instance_user_data(instance, (void *)6);
			break;
	}

	set_sound_instance_frequency(instance, get_system_sound_sample_default_frequency(sample->sound));
	return instance;
}

// FUNCTION: 0x4db260
void create_reverb_range(ENTITY *en, VECTOR *position, float radius)
{
	LINKED_LIST *list = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list;
	LINKED_LIST_ELEMENT *element = create_linked_list_element(list, 0, 0, 0);
	REVERB_RANGE *range;

	insert_linked_list_element_into_linked_list(element, list, NULL);
	range = (REVERB_RANGE *)(element + 1);
	range->position.x = position->x;
	range->position.y = position->y;
	range->position.z = position->z;
	range->position.w = position->w;
	range->radius = radius;
}

// FUNCTION: 0x4db2c0
void overload_sound_effect_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_SOUND_EFFECT] = create_sound_effect_entity_fn;
}
