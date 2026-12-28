/* \fr3\source\entity\people\director: camera sequences (FR2 has these in dt_updt.c; FR3 links them as a file of their
   own, name ours). Function names are FR2's. */

#include <entity.h>
#include <ent_data.h>
#include <director.h>

extern ENTITY *get_default_director_camera(ENTITY *camera);

// FUNCTION: 0x4e4a50
void start_camera_sequence(ENTITY *director, int sequence_id, int return_camera_group_id, ENTITY *return_camera_id, int loop)
{
	int active = ((DIRECTOR_ENTITY *)director->data)->active;

	if (active == 1)
	{
		ENTITY *camera_en = get_next_director_camera_in_groups(director, 0, &sequence_id, 1);

		if (!camera_en)
		{
			camera_en = get_next_director_camera_in_groups(director, camera_en, &return_camera_group_id, 1);
			if (camera_en)
				set_active_camera_for_director(director, camera_en, 0, 0);
			set_director_subject(director, return_camera_id);
		}
		else
		{
			((DIRECTOR_ENTITY *)director->data)->camera_sequence_active = 1;
			((DIRECTOR_ENTITY *)director->data)->camera_sequence_id = sequence_id;
			set_active_camera_for_director(director, camera_en, 1, 0);
			((DIRECTOR_ENTITY *)director->data)->camera_sequence_loop = loop;
			((DIRECTOR_ENTITY *)director->data)->return_subject = (int)return_camera_id;
			((DIRECTOR_ENTITY *)director->data)->return_camera_group_id = return_camera_group_id;
		}
	}
}

// FUNCTION: 0x4e4b10
void end_camera_sequence(ENTITY *director)
{
	ENTITY *return_camera_en;
	int id;

	((DIRECTOR_ENTITY *)director->data)->camera_sequence_active = 0;
	id = ((DIRECTOR_ENTITY *)director->data)->return_camera_group_id;
	return_camera_en = get_next_director_camera_in_groups(director, 0, &id, 1);
	if (((DIRECTOR_ENTITY *)director->data)->return_subject)
		set_director_subject(director, (ENTITY *)((DIRECTOR_ENTITY *)director->data)->return_subject);
	if (return_camera_en == get_default_director_camera(fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE)))
		set_active_camera_for_director(director, return_camera_en, 0, 0);
	else
		set_active_camera_for_director(director, return_camera_en, 1, 0);
}

// FUNCTION: 0x4e4bb0
void update_camera_sequence(ENTITY *director)
{
	int sequence_id;
	ENTITY *camera_en = get_entity_last_child(director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	float time_length = ((CAMERA_ENTITY *)camera_en->data)->current_time;
	float current_time = ((CAMERA_ENTITY *)camera_en->data)->time_length;

	if (current_time < time_length)
	{
		int index;
		int count;
		int loop;

		sequence_id = ((DIRECTOR_ENTITY *)director->data)->camera_sequence_id;
		index = ((DIRECTOR_ENTITY *)director->data)->camera_sequence_index + 1;
		count = ((DIRECTOR_ENTITY *)director->data)->camera_sequence_length;
		loop = ((DIRECTOR_ENTITY *)director->data)->camera_sequence_loop;

		if (index < count || loop == 1)
		{
			set_active_camera_for_director(director, get_next_director_camera_in_groups(director, camera_en, &sequence_id, 1), 0, 0);
			((DIRECTOR_ENTITY *)director->data)->camera_sequence_index = index;
		}
		else
			end_camera_sequence(director);
	}
}
