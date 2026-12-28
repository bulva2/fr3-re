/* \fr3\source\entity\people\director\dt_chg.c: choosing a director's next camera. A camera's group (data_ac) says what it
   is for; the functions with one parameter are run by the director's next update (set_director_function).
   Names are ours. */

#include <stddef.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <vector.h>
#include <gameflow.h>
#include <director.h>

extern VECTOR get_director_subject_position(ENTITY *subject);
extern int get_replay_mode(void);

static ENTITY *change_replay_camera(ENTITY *director, ENTITY *camera);
static int get_reverse_camera_active(ENTITY *director);

/* the next camera after this one (the first if there's none) that is in one of the groups */
// FUNCTION: 0x4e2ed0
ENTITY *get_next_director_camera_in_groups(ENTITY *director, ENTITY *camera, int *groups, int number_of_groups)
{
	ENTITY *found = NULL;
	ENTITY *next;

	if (camera)
	{
		next = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
		if (!next)
			next = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
	}
	else
		next = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
	while (next != camera && !found)
	{
		int group = ((CAMERA_ENTITY *)next->data)->group;
		int i;

		for (i = 0; i < number_of_groups; i++)
			if (group == groups[i] && group)
			{
				found = next;
				break;
			}
		next = fn_get_entity_child_succ[next->type][LIST_TYPE_DIRECTOR_CAMERA](next, LIST_TYPE_DIRECTOR_CAMERA);
		if (!next && camera)
			next = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
	}
	return found;
}

// FUNCTION: 0x4e2fd0
ENTITY *get_next_player_camera(ENTITY *director, ENTITY *camera)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	int number_of_players = ((SESSION_ENTITY *)session->data)->number_of_directors;

	if (number_of_players > 1)
	{
		int groups[2];

		groups[0] = 1;
		groups[1] = 3;
		return get_next_director_camera_in_groups(director, camera, groups, 2);
	}
	else
	{
		int groups[3];

		groups[0] = 1;
		groups[1] = 3;
		groups[2] = 2;
		return get_next_director_camera_in_groups(director, camera, groups, 3);
	}
}

// FUNCTION: 0x4e3060
ENTITY *change_to_look_ahead_camera(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	CAMERA_ENTITY *data = camera->data;
	int type = data->group;

	if (type == 8)
		*data->focus_timer = 1;
	else
	{
		int group = 8;

		camera = get_next_director_camera_in_groups(director, NULL, &group, 1);
		set_active_camera_for_director(director, camera, 0, 0);
		zero_time_acceleration(0);
	}
	return camera;
}

// FUNCTION: 0x4e3120
ENTITY *toggle_reverse_camera(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *next;

	switch (((CAMERA_ENTITY *)camera->data)->group)
	{
		int group;

		case 1:
			group = 11;
			next = get_next_director_camera_in_groups(director, camera, &group, 1);
			break;
		case 2:
		case 3:
			group = 12;
			next = get_next_director_camera_in_groups(director, camera, &group, 1);
			break;
		case 11:
		case 12:
			next = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_HISTORY](director,
				LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
			break;
		default:
			return NULL;
	}
	set_active_camera_for_director(director, next, 0, 0);
	return next;
}

// FUNCTION: 0x4e31e0
ENTITY *change_to_next_player_camera(ENTITY *director)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *next = camera;
	int type = ((CAMERA_ENTITY *)camera->data)->group;

	if (type != 12 && type != 11)
	{
		if (get_replay_mode() == 3)
			change_replay_camera(director, camera);
		else
		{
			next = get_next_player_camera(director, camera);
			set_director_tv_mode(director, 0, 0);
			set_active_camera_for_director(director, next, 0, 1);
		}
	}
	return next;
}

// FUNCTION: 0x4e32b0
ENTITY *toggle_tv_camera(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	int type = ((CAMERA_ENTITY *)camera->data)->group;

	if (type == 15 || type == 14)
	{
		camera = change_to_next_player_camera(director);
		set_director_tv_mode(director, 0, 0);
	}
	else
	{
		int group = 15;

		set_director_tv_mode(director, 1, 0);
		camera = get_next_director_camera_in_groups(director, NULL, &group, 1);
	}
	set_active_camera_for_director(director, camera, 0, 0);
	return camera;
}

// FUNCTION: 0x4e3350
static ENTITY *change_replay_camera(ENTITY *director, ENTITY *camera)
{
	int type = ((CAMERA_ENTITY *)camera->data)->group;
	ENTITY *next = NULL;

	switch (type)
	{
		int group;

		case 1:
		case 2:
		case 3:
			next = get_next_player_camera(director, camera);
			group = ((CAMERA_ENTITY *)next->data)->group;
			if (group == 1)
				toggle_tv_camera(director);
			else
			{
				set_active_camera_for_director(director, next, 0, 0);
				set_director_tv_mode(director, 0, 0);
			}
			break;
		case 14:
		case 15:
			group = 1;
			next = get_next_director_camera_in_groups(director, camera, &group, 1);
			set_active_camera_for_director(director, next, 0, 0);
			set_director_tv_mode(director, 0, 0);
			break;
		default:
#line 472 "\fr3\source\entity\people\director\dt_chg.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("DT_CHG: Invalid Camera Group Type %d", type);
			break;
	}
	return next;
}

// FUNCTION: 0x4e3430
ENTITY *change_to_subject_transition_camera(ENTITY *director)
{
	ENTITY *camera;
	VECTOR position;
	VECTOR previous_position;
	VECTOR difference;

	if (get_replay_mode() == 3)
		camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	else
	{
		ENTITY *previous_subject;
		ENTITY *subject;
		int group;

		if (get_reverse_camera_active(director) == 1)
			toggle_reverse_camera(director);
		group = 13;
		subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		previous_subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY](director,
			LIST_TYPE_DIRECTOR_SUBJECT_HISTORY);
		position = get_director_subject_position(subject);
		previous_position = get_director_subject_position(previous_subject);
		difference.x = position.x - previous_position.x;
		difference.y = position.y - previous_position.y;
		difference.z = position.z - previous_position.z;
		difference.w = position.w - previous_position.w;
		if (vector_xyz_magnitude(&difference) <= 1000.0f)
		{
			camera = get_next_director_camera_in_groups(director, NULL, &group, 1);
			set_active_camera_for_director(director, camera, 0, 0);
		}
		else
			camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	}
	return camera;
}

// FUNCTION: 0x4e3580
ENTITY *change_to_finish_line_camera(ENTITY *director)
{
	int group = 5;
	ENTITY *camera = get_next_director_camera_in_groups(director, NULL, &group, 1);

	set_active_camera_for_director(director, camera, 0, 0);
	return camera;
}

// FUNCTION: 0x4e35c0
static int get_reverse_camera_active(ENTITY *director)
{
	int result = 0;
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	switch (((CAMERA_ENTITY *)camera->data)->sub_type)
	{
		case 12:
		case 13:
			result = 1;
			break;
	}
	return result;
}
