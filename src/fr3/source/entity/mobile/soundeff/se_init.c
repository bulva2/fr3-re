/* \fr3\source\entity\mobile\soundeff\se_init.c: initialise_sound_effect_entity is FR2's name, the others are ours. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <soundeff.h>

// FUNCTION: 0x4db570
int initialise_sound_effect_entity(ENTITY *en, int sub_type)
{
	SOUND_EFFECT_ENTITY *raw;
	int loaded;

	set_entity_list_no_parent_on_insert_flag(0);
	raw = en->data;
	memset(&raw->data_88, 0, 0x8);
	memset(&raw->sub_type, 0, 0x70);
	((SOUND_EFFECT_ENTITY *)en->data)->sub_type = sub_type;
	if (raw->session_sound_effect_link.parent)
		insert_entity_into_parents_child_list(en, LIST_TYPE_SESSION_SOUND_EFFECT, raw->session_sound_effect_link.parent, NULL);
	insert_entity_into_parents_child_list(en, LIST_TYPE_UPDATE, update_entity[ENTITY_SUB_TYPE_UPDATE_SOUND_EFFECT], NULL);
	set_entity_list_no_parent_on_insert_flag(1);
	((SOUND_EFFECT_ENTITY *)en->data)->data_88 = 0;
	create_sound_effect_list(en);
	loaded = load_sound_effect_entity(en);
	if (loaded == 1)
		start_sound_effect_entity(en);
	return loaded;
}

// FUNCTION: 0x4db620
void start_sound_effect_entity(ENTITY *en)
{
	switch (((SOUND_EFFECT_ENTITY *)en->data)->sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			play_sound_effect_samples(en);
			break;
	}
}

// FUNCTION: 0x4db640
void deinitialise_sound_effect_entity(ENTITY *en)
{
	int sub_type = ((SOUND_EFFECT_ENTITY *)en->data)->sub_type;

	switch (sub_type)
	{
		case SOUND_EFFECT_SUB_TYPE_REVERB:
			break;
		case SOUND_EFFECT_SUB_TYPE_ANIMATED:
		case SOUND_EFFECT_SUB_TYPE_STATIC:
			destroy_sound_effect_samples(en);
			break;
		default:
#line 140 "\fr3\source\entity\mobile\soundeff\se_init.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("SE_INIT: Invalid Sound Effect Entity Sub Type %d", sub_type);
			break;
	}

	destroy_linked_list(((SOUND_EFFECT_ENTITY *)en->data)->sound_list);
	((SOUND_EFFECT_ENTITY *)en->data)->sound_list = NULL;
}
