/* \fr3\source\entity\mobile\soundeff\se_updt.c: updating the sounds of a track every frame. Function names are ours,
   after FR2's pattern. */

#include <stddef.h>
#include <debug.h>
#include <soundsys.h>
#include <soundeff.h>
#include <trackdb.h>

// FUNCTION: 0x4dbf10
void update_sound_effect_entity_fn(ENTITY *en)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;

	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			update_reverb_ranges(en);
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
			update_animated_sounds(en);
			break;
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			update_static_sounds(en);
			break;
		case SOUND_EFFECT_SUB_TYPE_INVALID:
		default:
#line 72 "\fr3\source\entity\mobile\soundeff\se_updt.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Entity Sub Type %d", sub_type);
			break;
	}
}

// FUNCTION: 0x4dbf70
void overload_sound_effect_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_SOUND_EFFECT] = update_sound_effect_entity_fn;
}

// FUNCTION: 0x4dbf80
void update_static_sounds(ENTITY *en)
{
	LINKED_LIST_ELEMENT *element = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list->first_element;

	while (element)
	{
		SOUND_EFFECT_SAMPLE *sample = (SOUND_EFFECT_SAMPLE *)(element + 1);
		int loop;

		if (sample->static_sound->play_type == STATIC_SOUND_PLAY_ONCE)
			update_static_sound(en, sample);

		for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
		{
			if (sample->groups[loop])
			{
				if (get_sound_effect_listener_active(loop) == 1)
					set_sound_group_balanced_volumes_from_desired_volume(sample->groups[loop], sample->volume);
				else
					set_sound_group_volume(sample->groups[loop], 0.0f);
			}
		}

		element = element->next;
	}
}

/* Plays the sound when a director's car reaches it. */
// FUNCTION: 0x4dc000
void update_static_sound(ENTITY *en, SOUND_EFFECT_SAMPLE *sample)
{
	ENTITY *session = fn_get_entity_parent[en->type][LIST_TYPE_SESSION_SOUND_EFFECT](en, LIST_TYPE_SESSION_SOUND_EFFECT);
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		if (((DIRECTOR_ENTITY *)director->data)->active)
		{
			ENTITY *car = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
				LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
			int reached = get_static_sound_reached(sample->static_sound, car);

			if (reached == 1)
			{
				if (!sample->triggered)
				{
					int lap = ((CAR_ENTITY *)car->data)->number_of_laps;
					int listener = ((DIRECTOR_ENTITY *)director->data)->player_index;

					get_static_sound_lap_play(sample->static_sound, lap);
					if (reached == 1)
						play_sound_effect_sample(sample, listener, SOUND_EFFECT_SUB_TYPE_STATIC);
					sample->triggered = 1;
				}
			}
			else
				sample->triggered = 0;
		}
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4dc0f0
void update_animated_sounds(ENTITY *en)
{
	TRACK_ANIMATING_OBJECT *objects = get_track_animating_objects();

	if (objects)
	{
		LINKED_LIST_ELEMENT *element = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list->first_element;

		while (element)
		{
			SOUND_EFFECT_SAMPLE *sample = (SOUND_EFFECT_SAMPLE *)(element + 1);
			int index = sample->animated_sound->object_index;
			OBJECT_3D_INSTANCE *instance = objects[index].instance;
			VECTOR position;
			int loop;

			position.x = instance->vp.position.x;
			position.y = instance->vp.position.y;
			position.z = instance->vp.position.z;
			position.w = instance->vp.position.w;

			for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
			{
				if (sample->groups[loop])
				{
					set_sound_group_position(sample->groups[loop], &position);
					if (get_sound_effect_listener_active(loop) == 1)
						set_sound_group_balanced_volumes_from_desired_volume(sample->groups[loop], sample->volume);
					else
						set_sound_group_volume(sample->groups[loop], 0.0f);
				}
			}

			element = element->next;
		}
	}
}

// FUNCTION: 0x4dc1a0
void update_reverb_ranges(ENTITY *en)
{
	ENTITY *session = fn_get_entity_parent[en->type][LIST_TYPE_SESSION_SOUND_EFFECT](en, LIST_TYPE_SESSION_SOUND_EFFECT);
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		int count = get_number_of_active_reverb_ranges(en, director);
		int active = ((DIRECTOR_ENTITY *)director->data)->reverb_active;

		if (count > 0)
		{
			if (!active)
				director_sound_stub_4e4cd0(director, 1);
		}
		else if (active == 1)
			director_sound_stub_4e4cd0(director, 0);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}
