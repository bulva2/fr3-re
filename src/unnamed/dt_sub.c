/* dt_sub.c (our name): the director's subjects, the cars its cameras follow. Like FR2's director subject file (its
   get_next_director_car_subject and friends), but the functions here are FR3's; names are addresses. Original range
   0x4e4ce0-0x4e531d. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>
#include <vector.h>
#include <game.h>
#include <string.h>

typedef struct
{
	char data_0[0x70];
	unsigned int data_70_0 : 1;
} SUBJECT_OBJECT;

/* A car as a director subject; known members only. */
typedef struct
{
	char data_0[0x14];
	VIEWPOINT viewpoint;
	char data_54[0x70];
	SUBJECT_OBJECT *data_c4;
	int object_id;
	char data_cc[0x50];
	int data_11c;
	char data_120[0xd4];
	int data_1f4;
} SUBJECT_CAR;

typedef struct
{
	char data_0[0x28];
	int player_index;
} SUBJECT_DRIVER;

/* A director camera; known members only. */
typedef struct
{
	char data_0[0xc];
	int sub_type;
	char data_10[0xb0];
	int data_c0;
	int data_c4;
	int data_c8;
} SUBJECT_CAMERA;

extern ENTITY *get_entity_last_child(ENTITY *en, LIST_TYPES type);
extern int get_car_is_active_subject(ENTITY *session, ENTITY *car);
extern int get_number_of_directors_with_finished_subject(ENTITY *session);
extern void initialise_camera_data(ENTITY *camera);
extern float *get_object_3d_collision_bounds(int id);
extern void multiply_3d_matrix_vector(VECTOR *result, VIEWPOINT *viewpoint, VECTOR *vector);

int get_car_allowed_as_director_subject(ENTITY *director, ENTITY *car);
int get_director_subject_change_allowed(ENTITY *director);
void set_director_subject(ENTITY *director, ENTITY *car);
int get_car_allowed_as_replay_subject(ENTITY *director, ENTITY *car);

// FUNCTION: 0x4e4ce0
void change_director_subject_forwards(ENTITY *director)
{
	if (get_director_subject_change_allowed(director) == 1)
	{
		ENTITY *first = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		ENTITY *car = get_entity_child_succ_circular(first, LIST_TYPE_SESSION_CAR);

		while (first != car)
		{
			if (get_car_allowed_as_director_subject(director, car) == 1)
			{
				set_director_subject(director, car);
				return;
			}
			car = get_entity_child_succ_circular(car, LIST_TYPE_SESSION_CAR);
		}
	}
}

// FUNCTION: 0x4e4d80
int get_car_allowed_as_director_subject(ENTITY *director, ENTITY *car)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	int busy = get_car_is_active_subject(session, car);
	int result = 0;

	if (!busy)
	{
		switch (((SUBJECT_CAR *)car->data)->data_11c)
		{
			case 0:
			case 2:
			case 4:
			case 6:
				result = 0;
				break;
			default:
				result = ((SUBJECT_CAR *)car->data)->data_c4->data_70_0;
		}
	}
	return result;
}

// FUNCTION: 0x4e4df0
int get_director_subject_change_allowed(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	int sub_type = ((SUBJECT_CAMERA *)camera->data)->sub_type;

	return sub_type != 6;
}

// FUNCTION: 0x4e4e30
ENTITY *get_director_player_car(ENTITY *director)
{
	ENTITY *result = NULL;
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);

	if (!get_attract_mode_running())
	{
		int player_index = ((DIRECTOR_ENTITY *)director->data)->player_index;
		ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

		while (car)
		{
			ENTITY *driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
			int driver_index = ((SUBJECT_DRIVER *)driver->data)->player_index;

			if (driver_index == player_index)
			{
				result = car;
				break;
			}
			car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
		}
	}
	return result;
}

// FUNCTION: 0x4e4ee0
void set_director_subject(ENTITY *director, ENTITY *car)
{
	int active = ((DIRECTOR_ENTITY *)director->data)->active;

	if (active == 1)
	{
		ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		int data_110 = ((DIRECTOR_ENTITY *)director->data)->data_110;

		if (!data_110 && car != subject)
		{
			ENTITY *camera;

			((DIRECTOR_ENTITY *)director->data)->subject_time = 0;
			if (!fn_get_entity_parent[car->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](car, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT)
				&& subject)
			{
				unlink_entity_children(director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
				unlink_entity_children(director, LIST_TYPE_DIRECTOR_SUBJECT_HISTORY);
				insert_entity_into_parents_child_list(subject, LIST_TYPE_DIRECTOR_SUBJECT_HISTORY, director, 0);
			}
			insert_entity_into_parents_child_list(car, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT, director, 0);
			((DIRECTOR_ENTITY *)director->data)->tv_camera_chosen = 0;
			camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
			while (camera)
			{
				int data_c0 = ((SUBJECT_CAMERA *)camera->data)->data_c0;
				int data_c4;

				if (data_c0 == 1)
					reinitialise_camera_entity(camera, 0);
				data_c4 = ((SUBJECT_CAMERA *)camera->data)->data_c4;
				if (data_c4 == 1)
					initialise_camera_data(camera);
				((SUBJECT_CAMERA *)camera->data)->data_c8 = 1;
				camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera,
					LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
			}
		}
	}
}

// FUNCTION: 0x4e5040
ENTITY *get_director_default_subject(ENTITY *director)
{
	ENTITY *result = NULL;
	int index = ((DIRECTOR_ENTITY *)director->data)->player_index + 1;
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	int count = 0;
	ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car && count != index)
	{
		count++;
		if (count == index)
			result = car;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	return result;
}

// FUNCTION: 0x4e50e0
VECTOR get_director_subject_position(ENTITY *car)
{
	VIEWPOINT viewpoint;
	VECTOR offset;
	VECTOR position;
	float *box;

	copy_matrix(&viewpoint, &((SUBJECT_CAR *)car->data)->viewpoint);
	box = get_object_3d_collision_bounds(((SUBJECT_CAR *)car->data)->object_id);
	offset.x = 0;
	offset.y = 0;
	offset.z = 0;
	offset.w = 0;
	offset.x = (box[1] + box[0]) * 0.5f;
	offset.z = (box[5] + box[4]) * 0.5f;
	multiply_3d_matrix_vector(&offset, &viewpoint, &offset);
	position = ((SUBJECT_CAR *)car->data)->viewpoint.position;
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	return position;
}

// FUNCTION: 0x4e51a0
ENTITY *get_director_replay_subject(ENTITY *director)
{
	ENTITY *result = NULL;
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	ENTITY *car = get_entity_last_child(session, LIST_TYPE_SESSION_CAR);
	int count = get_number_of_directors_with_finished_subject(session);

	while (car && !result)
	{
		if (get_car_allowed_as_replay_subject(director, car) == 1)
		{
			result = fn_get_entity_child_pred[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
			if (result && (!get_car_allowed_as_replay_subject(director, result) || count > 1))
			{
				result = car;
				break;
			}
		}
		car = fn_get_entity_child_pred[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	return result;
}

// FUNCTION: 0x4e5270
int get_car_allowed_as_replay_subject(ENTITY *director, ENTITY *car)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	int result = 0;
	int busy;
	int data_1f4;

	if (fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT) == car)
		busy = 0;
	else
		busy = get_car_is_active_subject(session, car);
	data_1f4 = ((SUBJECT_CAR *)car->data)->data_1f4;
	if (!busy && data_1f4 != -2)
		result = 1;
	return result;
}

// FUNCTION: 0x4e5300
int get_director_subject_finished(ENTITY *director)
{
	int data_1f4 = ((SUBJECT_CAR *)get_director_player_car(director)->data)->data_1f4;
	int result = 0;

	if (data_1f4 == -2)
		result = 1;
	return result;
}
