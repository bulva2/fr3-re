/* \fr3\source\entity\mobile\soundeff\se_dstry.c: destroying the sounds of a track. Function names are ours. */

#include <stddef.h>
#include <debug.h>
#include <safemem.h>
#include <gamepool.h>
#include <soundeff.h>

// FUNCTION: 0x4db2d0
void destroy_sound_effect_entity_fn(ENTITY *en)
{
	void *data = en->data;

	deinitialise_sound_effect_entity(en);
	delete_entity_from_parents_child_list(en, LIST_TYPE_SESSION_SOUND_EFFECT);
	delete_entity_from_parents_child_list(en, LIST_TYPE_UPDATE);
	safe_free(get_game_memory_pool(0x2c), data);
	set_free_entity(en);
}

// FUNCTION: 0x4db320
void destroy_sound_effect_entity_family_fn(ENTITY *en)
{
	destroy_entity(en);
}

// FUNCTION: 0x4db330
void kill_sound_effect_entity_fn(ENTITY *en)
{
}

// FUNCTION: 0x4db340
void destroy_sound_effect_samples(ENTITY *en)
{
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	LINKED_LIST_ELEMENT *element = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list->first_element;

	while (element)
	{
		SOUND_EFFECT_SAMPLE *sample = (SOUND_EFFECT_SAMPLE *)(element + 1);
		int loop;

		for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
		{
			if (sample->groups[loop])
			{
				destroy_sound_group(pool, sample->groups[loop]);
				sample->groups[loop] = NULL;
				destroy_sound_effect_sample_data(en, sample);
			}
		}

		element = element->next;
	}
}

// FUNCTION: 0x4db3c0
void destroy_sound_effect_sample(ENTITY *en, SOUND_EFFECT_SAMPLE *sample)
{
	LINKED_LIST *list = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list;
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	LINKED_LIST_ELEMENT *element = list->first_element;

	while (element)
	{
		LINKED_LIST_ELEMENT *next = element->next;

		if ((SOUND_EFFECT_SAMPLE *)(element + 1) == sample)
		{
			int loop;

			for (loop = 0; loop < MAX_SOUND_EFFECT_LISTENERS; loop++)
			{
				destroy_sound_effect_sample_data(en, sample);
				if (sample->groups[loop])
					destroy_sound_group(pool, sample->groups[loop]);
			}

			destroy_linked_list_element(element);
		}
		element = next;
	}
}

// FUNCTION: 0x4db460
void destroy_sound_effect_sample_data(ENTITY *en, SOUND_EFFECT_SAMPLE *sample)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;

	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
			if (sample->animated_sound)
			{
				safe_free(get_game_memory_pool(0x2c), sample->animated_sound);
				sample->animated_sound = NULL;
			}
			break;
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			if (sample->static_sound)
			{
				safe_free(get_game_memory_pool(0x2c), sample->static_sound);
				sample->static_sound = NULL;
			}
			break;
		case SOUND_EFFECT_SUB_TYPE_INVALID:
		default:
#line 241 "\fr3\source\entity\mobile\soundeff\se_dstry.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Sound Effect Entity Sub Type %d", sub_type);
			break;
	}
}

// FUNCTION: 0x4db4e0
void destroy_reverb_range(ENTITY *en, REVERB_RANGE *range)
{
	LINKED_LIST *list = ((SOUND_EFFECT_ENTITY *)en->data)->sound_list;
	MEMORY_POOL pool = get_game_memory_pool(0x2c);
	LINKED_LIST_ELEMENT *element = list->first_element;

	while (element)
	{
		LINKED_LIST_ELEMENT *next = element->next;

		if ((REVERB_RANGE *)(element + 1) == range)
			destroy_linked_list_element(element);
		element = next;
	}
}

// FUNCTION: 0x4db520
void overload_sound_effect_destroy_functions(void)
{
	fn_destroy_entity[ENTITY_TYPE_SOUND_EFFECT] = destroy_sound_effect_entity_fn;
	fn_destroy_entity_family[ENTITY_TYPE_SOUND_EFFECT] = destroy_sound_effect_entity_family_fn;
	fn_kill_entity[ENTITY_TYPE_SOUND_EFFECT] = kill_sound_effect_entity_fn;
}
