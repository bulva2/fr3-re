/* \fr3\source\entity\mobile\soundeff\soundeff.c: playing the sounds of a track. Function names are ours. */

#include <stddef.h>
#include <debug.h>
#include <random.h>
#include <soundsys.h>
#include <soundeff.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

// FUNCTION: 0x4daa00
void play_sound_effect_samples(ENTITY *en)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;
	LINKED_LIST_ELEMENT *element = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list->first_element;

	while (element)
	{
		SOUND_EFFECT_SAMPLE *sample = (SOUND_EFFECT_SAMPLE *)(element + 1);
		int loop;

		for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
		{
			if (sample->groups[loop])
			{
				if (sub_type == SOUND_EFFECT_SUB_TYPE_ANIMATED)
					play_sound_effect_sample(sample, loop, sub_type);
				else if (sub_type == SOUND_EFFECT_SUB_TYPE_STATIC && sample->static_sound->play_type == STATIC_SOUND_PLAY_LOOPING)
					play_sound_effect_sample(sample, loop, sub_type);
			}
		}

		element = element->next;
	}
}

// FUNCTION: 0x4daa80
void play_sound_effect_sample(SOUND_EFFECT_SAMPLE *sample, int listener, int sub_type)
{
	set_sound_group_volume(sample->groups[listener], sample->volume);
	set_sound_group_volume_range(sample->groups[listener], sample->volume_fade_start_distance, sample->volume_fade_end_distance);
	set_sound_group_priority(sample->groups[listener], 1.0f);
	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
			play_animated_sound(sample->animated_sound, listener, sample->groups);
			break;
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			play_static_sound(sample->static_sound, listener, sample->groups);
			break;
		default:
#line 136 "\fr3\source\entity\mobile\soundeff\soundeff.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Sample Sub Type %d", sub_type);
			break;
	}
}

// FUNCTION: 0x4dab00
void play_sound_effect_group(int listener, SOUND_GROUP *group, int flags)
{
	if (get_sound_effect_listener_active(listener) == 1)
	{
		if (flags == 1)
			play_sound_group(group, 1);
		else
			play_sound_group(group, 2);
	}
}

// FUNCTION: 0x4dab30
void play_static_sound(STATIC_SOUND *sound, int listener, SOUND_GROUP **groups)
{
	set_sound_group_position(groups[listener], &sound->position);
	if (sound->play_type == STATIC_SOUND_PLAY_LOOPING)
		play_sound_effect_group(listener, groups[listener], 1);
	else
		play_sound_effect_group(listener, groups[listener], 2);
}

// FUNCTION: 0x4dab80
void play_animated_sound(ANIMATED_SOUND *sound, int listener, SOUND_GROUP **groups)
{
	play_sound_effect_group(listener, groups[listener], 1);
}

/* Whether the car is just before the sound. */
// FUNCTION: 0x4dab90
int get_static_sound_reached(STATIC_SOUND *sound, ENTITY *car)
{
	float interpolant = ((CAR_ENTITY *)car->data)->interpolant;
	float range = sound->interpolant - interpolant;
	int reached = 0;

	if (range > 0.0f)
	{
		float wrapped_range = 1.0f - interpolant + sound->interpolant;
		float closest_range = MIN(wrapped_range, range);

		if (closest_range < 0.001f)
			reached = 1;
	}
	return reached;
}

// FUNCTION: 0x4dac00
int get_static_sound_lap_play(STATIC_SOUND *sound, int lap)
{
	int play = 0;

	switch (sound->lap_play_type)
	{
		case SOUND_EFFECT_LAP_PLAY_ALWAYS:
			play = 1;
			break;
		case SOUND_EFFECT_LAP_PLAY_EVERY_N_LAPS:
			play = get_static_sound_lap_play_every_n_laps(sound, lap);
			break;
		case SOUND_EFFECT_LAP_PLAY_RANDOM:
			play = get_static_sound_lap_play_random();
			break;
		case SOUND_EFFECT_LAP_PLAY_INVALID:
		default:
#line 333 "\fr3\source\entity\mobile\soundeff\soundeff.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Lap Play Type %d", sound->lap_play_type);
			break;
	}

	return play;
}

// FUNCTION: 0x4dac70
int get_static_sound_lap_play_every_n_laps(STATIC_SOUND *sound, int lap)
{
	int play = 0;

	if (lap % sound->number_of_laps == 0)
		play = 1;
	return play;
}

// FUNCTION: 0x4dac90
int get_static_sound_lap_play_random(void)
{
	int play = 0;

	game_random_number_seed = game_random_number_seed * 1103515245 + 12345;
	if (((game_random_number_seed >> 16) & 0x7fff) % 3 == 0)
		play = 1;
	return play;
}

// FUNCTION: 0x4dacd0
int get_reverb_range_active(REVERB_RANGE *range, ENTITY *camera)
{
	VECTOR difference;
	int active = 0;
	VECTOR position = ((CAMERA_ENTITY *)camera->data)->viewpoint.position;

	difference.x = range->position.x - position.x;
	difference.y = range->position.y - position.y;
	difference.z = range->position.z - position.z;
	difference.w = range->position.w - position.w;
	if (vector_xyz_magnitude(&difference) <= range->radius)
		active = 1;
	return active;
}

// FUNCTION: 0x4dad30
int get_number_of_active_reverb_ranges(ENTITY *en, ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	int count = 0;
	LINKED_LIST_ELEMENT *element = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list->first_element;

	while (element)
	{
		if (get_reverb_range_active((REVERB_RANGE *)(element + 1), camera) == 1)
			count++;
		element = element->next;
	}

	return count;
}

// FUNCTION: 0x4dad90
SOUND_ID find_sound_effect_sample(ENTITY *en, char *name)
{
	SOUND_BANK bank = get_sound_effect_bank(en);
	SOUND_ID sound;

	get_sound_bank_valid(bank);
	sound = find_sound_sample(bank, name);
	get_sound_id_valid(sound);
	return sound;
}

// FUNCTION: 0x4dadb0
ENTITY *get_sound_effect_entity(int sub_type)
{
	ENTITY *session = get_session_entity();
	ENTITY *found = NULL;
	ENTITY *en = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_SOUND_EFFECT](session, LIST_TYPE_SESSION_SOUND_EFFECT);

	while (en)
	{
		int type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;

		if (type == sub_type)
			found = en;
		en = fn_get_entity_child_succ[en->type][LIST_TYPE_SESSION_SOUND_EFFECT](en, LIST_TYPE_SESSION_SOUND_EFFECT);
	}

	return found;
}

/* The sounds aren't heard with two of the cameras. */
// FUNCTION: 0x4dae10
int get_sound_effect_listener_active(int listener)
{
	int active = 0;
	ENTITY *director = get_director_entity(get_session_entity(), listener);

	if (director)
	{
		ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		/* source uncertain: the test does nothing (director was just used), but it gives the original's registers */
		if (director)
			active = 0;
		switch (((CAMERA_ENTITY *)camera->data)->sub_type)
		{
			case 2:
			case 14:
				active = 0;
				break;
			default:
				active = 1;
				break;
		}
	}
	return active;
}
