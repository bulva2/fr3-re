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

extern VECTOR func_4e50e0(ENTITY *subject);
extern int get_replay_mode(void);

static ENTITY *change_replay_camera(ENTITY *director, ENTITY *camera);
static int func_4e35c0(ENTITY *director);

/* the next camera after this one (the first if there's none) that is in one of the groups */
// FUNCTION: 0x4e2ed0
ENTITY *func_4e2ed0(ENTITY *director, ENTITY *camera, int *groups, int number_of_groups)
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
		int group = ((CAMERA_ENTITY *)next->data)->data_ac;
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
	int number_of_players = ((SESSION_ENTITY *)session->data)->data_48;

	if (number_of_players > 1)
	{
		int groups[2];

		groups[0] = 1;
		groups[1] = 3;
		return func_4e2ed0(director, camera, groups, 2);
	}
	else
	{
		int groups[3];

		groups[0] = 1;
		groups[1] = 3;
		groups[2] = 2;
		return func_4e2ed0(director, camera, groups, 3);
	}
}

// FUNCTION: 0x4e3060
ENTITY *func_4e3060(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	CAMERA_ENTITY *data = camera->data;
	int type = data->data_ac;

	if (type == 8)
		*data->data_e8 = 1;
	else
	{
		int group = 8;

		camera = func_4e2ed0(director, NULL, &group, 1);
		set_active_camera_for_director(director, camera, 0, 0);
		zero_time_acceleration(0);
	}
	return camera;
}

// FUNCTION: 0x4e3120
ENTITY *func_4e3120(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *next;

	switch (((CAMERA_ENTITY *)camera->data)->data_ac)
	{
		int group;

		case 1:
			group = 11;
			next = func_4e2ed0(director, camera, &group, 1);
			break;
		case 2:
		case 3:
			group = 12;
			next = func_4e2ed0(director, camera, &group, 1);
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
ENTITY *func_4e31e0(ENTITY *director)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *next = camera;
	int type = ((CAMERA_ENTITY *)camera->data)->data_ac;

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
ENTITY *func_4e32b0(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	int type = ((CAMERA_ENTITY *)camera->data)->data_ac;

	if (type == 15 || type == 14)
	{
		camera = func_4e31e0(director);
		set_director_tv_mode(director, 0, 0);
	}
	else
	{
		int group = 15;

		set_director_tv_mode(director, 1, 0);
		camera = func_4e2ed0(director, NULL, &group, 1);
	}
	set_active_camera_for_director(director, camera, 0, 0);
	return camera;
}

// FUNCTION: 0x4e3350
static ENTITY *change_replay_camera(ENTITY *director, ENTITY *camera)
{
	int type = ((CAMERA_ENTITY *)camera->data)->data_ac;
	ENTITY *next = NULL;

	switch (type)
	{
		int group;

		case 1:
		case 2:
		case 3:
			next = get_next_player_camera(director, camera);
			group = ((CAMERA_ENTITY *)next->data)->data_ac;
			if (group == 1)
				func_4e32b0(director);
			else
			{
				set_active_camera_for_director(director, next, 0, 0);
				set_director_tv_mode(director, 0, 0);
			}
			break;
		case 14:
		case 15:
			group = 1;
			next = func_4e2ed0(director, camera, &group, 1);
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
ENTITY *func_4e3430(ENTITY *director)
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

		if (func_4e35c0(director) == 1)
			func_4e3120(director);
		group = 13;
		subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		previous_subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_SUBJECT_HISTORY](director,
			LIST_TYPE_DIRECTOR_SUBJECT_HISTORY);
		position = func_4e50e0(subject);
		previous_position = func_4e50e0(previous_subject);
		difference.x = position.x - previous_position.x;
		difference.y = position.y - previous_position.y;
		difference.z = position.z - previous_position.z;
		difference.w = position.w - previous_position.w;
		if (vector_xyz_magnitude(&difference) <= 1000.0f)
		{
			camera = func_4e2ed0(director, NULL, &group, 1);
			set_active_camera_for_director(director, camera, 0, 0);
		}
		else
			camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	}
	return camera;
}

// FUNCTION: 0x4e3580
ENTITY *func_4e3580(ENTITY *director)
{
	int group = 5;
	ENTITY *camera = func_4e2ed0(director, NULL, &group, 1);

	set_active_camera_for_director(director, camera, 0, 0);
	return camera;
}

// FUNCTION: 0x4e35c0
static int func_4e35c0(ENTITY *director)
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
