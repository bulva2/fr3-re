/* Object 364 (probably \fr3\source\entity\mobile\mounting\mo_updt.c): moves the mountings of the cameras each frame. Names follow
   FR2's where it has the function, ours otherwise. */

#include <entity.h>
#include <ent_data.h>
#include <frametime.h>
#include <gameflow.h>
#include <linklist.h>
#include <matrix.h>
#include <random.h>
#include <trackdb.h>
#include <vector.h>
#include <mounting.h>
#include <3dcamera.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define RANDOM_NUMBER() (((game_random_number_seed = game_random_number_seed * 1103515245 + 12345) >> 16) & 0x7fff)

/* MOUNTING_ENTITY's data_b4: a move along the track */
typedef struct
{
	float start;
	float interpolant;
	float distance;
	float brake_distance;
	float speed;
} MOUNTING_MOVE;

/* MOUNTING_ENTITY's data_b8; known members only */
typedef struct
{
	char unknown_0[0x10];
	VECTOR velocity;
} MOUNTING_FREE_MOVE;

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x48];
	float vertex_spacing;
} TRACK_DATA;

/* one of get_track_boundary_lines()'s */
struct TRACK_BOUNDARY_LINE
{
	int unknown_0;
	float x;
	float z;
	float direction_x;
	float direction_z;
	float length;
	float unknown_18;
};

typedef struct
{
	VECTOR position;
	float radius;
	int data_14;
} COLLISION_SPHERE;

/* a rigid body; known members only */
typedef struct
{
	char unknown_0[2];
	unsigned char data_2;
	char unknown_3[9];
	ENTITY *en;
} RIGID_BODY;

extern TRACK_DATA *do_not_use_externd_ai_track;

extern int infinite_line_line_2d_intercept(VECTOR start1, VECTOR end1, VECTOR start2, VECTOR end2, VECTOR *intersection, float *distance1, float *distance2);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern VECTOR get_director_subject_position(ENTITY *subject);
extern LINKED_LIST *get_rigid_body_list(int list);
extern int collision_check_sphere_with_rigid_body(COLLISION_SPHERE *sphere, RIGID_BODY *rb, VECTOR *position);

void update_mounting(ENTITY *mounting_en, int force);
void update_mounting_control(ENTITY *mounting_en);
void update_free_mounting(ENTITY *mounting_en);
void update_mounting_artist_position(ENTITY *mounting_en);
void update_mounting_programmed_position(ENTITY *mounting_en);
void update_mounting_shake(ENTITY *mounting_en);
void set_mounting_shake_target(ENTITY *mounting_en);
VECTOR get_updated_mounting_bound_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_follow_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_transition_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_track_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_side_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_previous_camera_position(ENTITY *mounting_en);
VECTOR get_updated_mounting_swing_position(ENTITY *mounting_en);
int update_mounting_collision_with_barriers(ENTITY *mounting_en, VECTOR *desired_mounting_position);
void update_mounting_collision_with_cars(ENTITY *mounting_en, VECTOR *desired_mounting_position);
void update_mounting_collision_with_car(int player_index, RIGID_BODY *rb, VECTOR *position);
void set_mounting_car_translucency(int player_index, RIGID_BODY *rb, VECTOR *position, VECTOR *new_position);

// FUNCTION: 0x4d74a0
void update_mounting_entity_fn(ENTITY *mounting_en)
{
	update_mounting(mounting_en, 0);
}

// FUNCTION: 0x4d74b0
void update_mounting(ENTITY *mounting_en, int force)
{
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *active_camera_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director_en, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	if (active_camera_en == camera_en || force == 1)
	{
		if (((MOUNTING_ENTITY *)mounting_en->data)->free_move)
			update_free_mounting(mounting_en);
		else
			update_mounting_control(mounting_en);
	}
}

// FUNCTION: 0x4d7560
void update_mounting_control(ENTITY *mounting_en)
{
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	int sub_type = ((CAMERA_ENTITY *)camera_en->data)->sub_type;
	VECTOR *position = &((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;

	switch (sub_type)
	{
		case 1:
		case 2:
			update_mounting_artist_position(mounting_en);
			break;
		default:
			update_mounting_programmed_position(mounting_en);
			break;
	}
	if (sub_type != 3 && sub_type != 12)
		update_mounting_collision_with_cars(mounting_en, position);
}

// FUNCTION: 0x4d75d0
void update_free_mounting(ENTITY *mounting_en)
{
	VIEWPOINT viewpoint;
	VECTOR velocity;
	VECTOR position;
	ENTITY *camera_en;
	VECTOR new_position;
	MOUNTING_FREE_MOVE *move = ((MOUNTING_ENTITY *)mounting_en->data)->free_move;

	position = ((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;
	camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	copy_matrix(&viewpoint, &((CAMERA_ENTITY *)camera_en->data)->viewpoint);
	multiply_3d_matrix_vector(&velocity, &viewpoint, &move->velocity);
	new_position.x = position.x + velocity.x;
	new_position.y = position.y + velocity.y;
	new_position.z = position.z + velocity.z;
	new_position.w = position.w + velocity.w;
	((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position = new_position;
}

// FUNCTION: 0x4d7680
void update_mounting_artist_position(ENTITY *mounting_en)
{
	CAR_ENTITY *car_raw;
	VECTOR target_position;
	float current_time;
	int sub_type;
	ENTITY *camera_en;
	VIEWPOINT target_attitude;
	VIEWPOINT artist_vp;
	struct CAMERA_DATA_STRUCT *camera_data;
	VECTOR mounting_position;

	camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	camera_data = ((CAMERA_ENTITY *)camera_en->data)->camera_data;
	current_time = ((CAMERA_ENTITY *)camera_en->data)->current_time;
	get_object_3d_camera_viewpoint(camera_data, current_time, &artist_vp);
	sub_type = ((CAMERA_ENTITY *)camera_en->data)->sub_type;
	if (sub_type == 1)
	{
		ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
		ENTITY *target_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

		if (target_en)
		{
			copy_matrix(&target_attitude, &((CAR_ENTITY *)target_en->data)->viewpoint);
			multiply_3d_matrix_vector(&artist_vp.position, &target_attitude, &artist_vp.position);
			artist_vp.position.x = target_attitude.position.x + artist_vp.position.x;
			artist_vp.position.y = target_attitude.position.y + artist_vp.position.y;
			artist_vp.position.z = target_attitude.position.z + artist_vp.position.z;
			artist_vp.position.w = target_attitude.position.w + artist_vp.position.w;
			mounting_position.x = artist_vp.position.x - target_attitude.position.x;
			mounting_position.y = artist_vp.position.y - target_attitude.position.y;
			mounting_position.z = artist_vp.position.z - target_attitude.position.z;
			mounting_position.w = artist_vp.position.w - target_attitude.position.w;
			mounting_position = scale_artist_car_centric_mounting_animation(mounting_en, target_en, mounting_position);
			artist_vp.position.x = target_attitude.position.x + mounting_position.x;
			artist_vp.position.y = target_attitude.position.y + mounting_position.y;
			artist_vp.position.z = target_attitude.position.z + mounting_position.z;
			artist_vp.position.w = target_attitude.position.w + mounting_position.w;
			car_raw = target_en->data;
			target_position = car_raw->viewpoint.position;
			((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position = target_position;
		}
	}
	{
		MOUNTING_ENTITY *raw = mounting_en->data;

		raw->viewpoint.position = artist_vp.position;
	}
}

// FUNCTION: 0x4d7880
void update_mounting_programmed_position(ENTITY *mounting_en)
{
	int sub_type;
	VECTOR velocity;
	ENTITY *camera_en;
	ENTITY *director_en;
	ENTITY *target_en;
	VECTOR position;

	camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	target_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	sub_type = ((CAMERA_ENTITY *)camera_en->data)->sub_type;
	switch (sub_type)
	{
		case 1:
		case 3:
		case 4:
		case 12:
			position = get_updated_mounting_bound_position(mounting_en);
			break;
		case 5:
			position = get_updated_mounting_follow_position(mounting_en);
			break;
		case 7:
			position = get_updated_mounting_transition_position(mounting_en);
			break;
		case 8:
			position = get_updated_mounting_track_position(mounting_en);
			break;
		case 10:
			position = get_updated_mounting_side_position(mounting_en);
			break;
		case 11:
			position = get_updated_mounting_previous_camera_position(mounting_en);
			break;
		case 13:
			position = get_updated_mounting_swing_position(mounting_en);
			break;
		default:
		{
			VECTOR offset;

			position = get_director_subject_position(target_en);
			offset = get_mounting_offset(mounting_en);
			position.x = position.x + offset.x;
			position.y = position.y + offset.y;
			position.z = position.z + offset.z;
			position.w = position.w + offset.w;
			break;
		}
	}
	velocity = ((CAR_ENTITY *)target_en->data)->velocity;
	((MOUNTING_ENTITY *)mounting_en->data)->velocity = velocity;
	update_mounting_collision_with_barriers(mounting_en, &position);
	((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position = position;
	keep_mounting_above_ground(mounting_en);
	update_mounting_shake(mounting_en);
}

// FUNCTION: 0x4d79f0
void update_mounting_shake(ENTITY *mounting_en)
{
	CAMERA_SHAKE *shake = ((MOUNTING_ENTITY *)mounting_en->data)->shake;

	if (shake && shake->enabled == 1)
	{
		VECTOR delta;
		float step;
		MOUNTING_ENTITY *raw;

		if (shake->time > shake->period)
			set_mounting_shake_target(mounting_en);
		shake->time += game_delta_time;
		step = game_delta_time * shake->speed_scale * shake->speed;
		delta.x = shake->target.x - shake->offset.x;
		delta.y = shake->target.y - shake->offset.y;
		delta.z = shake->target.z - shake->offset.z;
		delta.w = shake->target.w - shake->offset.w;
		delta.x *= step;
		delta.y *= step;
		delta.z *= step;
		delta.w *= step;
		shake->offset.x += delta.x;
		shake->offset.y += delta.y;
		shake->offset.z += delta.z;
		shake->offset.w += delta.w;
		raw = mounting_en->data;
		raw->viewpoint.position.x += shake->offset.x;
		raw->viewpoint.position.y += shake->offset.y;
		raw->viewpoint.position.z += shake->offset.z;
		raw->viewpoint.position.w += shake->offset.w;
	}
}

// FUNCTION: 0x4d7af0
void set_mounting_shake_target(ENTITY *mounting_en)
{
	VIEWPOINT viewpoint;
	int positive;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	CAMERA_SHAKE *shake = ((MOUNTING_ENTITY *)mounting_en->data)->shake;

	copy_matrix(&viewpoint, &((CAMERA_ENTITY *)camera_en->data)->viewpoint);
	positive = RANDOM_NUMBER() % 2;
	shake->target.x = 0.0f;
	shake->target.y = 0.0f;
	shake->target.z = 0.0f;
	shake->target.w = 0.0f;
	shake->target.x = RANDOM_NUMBER() / 32767.0f;
	shake->target.y = RANDOM_NUMBER() / 32767.0f;
	vector_xyz_safe_normalise_function(&shake->target, &shake->target);
	shake->target.x *= shake->amplitude;
	shake->target.y *= shake->amplitude;
	shake->target.z *= shake->amplitude;
	shake->target.w *= shake->amplitude;
	multiply_3d_matrix_vector(&shake->target, &viewpoint, &shake->target);
	if (!positive)
	{
		shake->target.x = -shake->target.x;
		shake->target.y = -shake->target.y;
		shake->target.z = -shake->target.z;
		shake->target.w = -shake->target.w;
	}
	shake->time = 0.0f;
}

// FUNCTION: 0x4d7c60
VECTOR get_updated_mounting_bound_position(ENTITY *mounting_en)
{
	VECTOR position = get_mounting_bound_position(mounting_en);

	return position;
}

// FUNCTION: 0x4d7c90
VECTOR get_updated_mounting_follow_position(ENTITY *mounting_en)
{
	VECTOR position = get_mounting_follow_position(mounting_en);

	return position;
}

// FUNCTION: 0x4d7cc0
VECTOR get_updated_mounting_transition_position(ENTITY *mounting_en)
{
	VECTOR position = get_mounting_transition_position(mounting_en);

	return position;
}

// FUNCTION: 0x4d7cf0
VECTOR get_updated_mounting_track_position(ENTITY *mounting_en)
{
	VECTOR position;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	int *state = ((CAMERA_ENTITY *)camera_en->data)->focus_timer;
	int current_state = *state;

	if (current_state == 3)
	{
		MOUNTING_MOVE *move = (MOUNTING_MOVE *)((MOUNTING_ENTITY *)mounting_en->data)->track_move;
		float vertex_spacing = do_not_use_externd_ai_track->vertex_spacing;
		float distance_left = move->distance - move->interpolant * vertex_spacing;
		float step = move->speed * frame_time;

		if (distance_left > 0.1f)
		{
			float brake_distance = move->distance - move->brake_distance;
			float interpolant;

			if (distance_left < brake_distance)
				step *= 1.0f - (brake_distance - distance_left) / brake_distance;
			step /= vertex_spacing;
			move->interpolant += step;
			interpolant = move->start + move->interpolant;
			if (interpolant > 1.0f)
				interpolant = interpolant + -1.0f;
			else if (interpolant < 0.0f)
				interpolant += 1.0f;
			((MOUNTING_ENTITY *)mounting_en->data)->interpolant = interpolant;
		}
		else
			*state = 2;
	}
	position = get_mounting_track_position(mounting_en);
	return position;
}

// FUNCTION: 0x4d7e10
VECTOR get_updated_mounting_side_position(ENTITY *mounting_en)
{
	VECTOR position = get_mounting_side_position(mounting_en);

	return position;
}

// FUNCTION: 0x4d7e40
VECTOR get_updated_mounting_previous_camera_position(ENTITY *mounting_en)
{
	float *time = ((MOUNTING_ENTITY *)mounting_en->data)->blend;
	VECTOR position = get_mounting_previous_camera_position(mounting_en);

	if (*time > 0.0f)
	{
		*time -= 1.0f * game_delta_time;
		*time = MAX(*time, 0.0f);
	}
	return position;
}

// FUNCTION: 0x4d7eb0
VECTOR get_updated_mounting_swing_position(ENTITY *mounting_en)
{
	VECTOR position = get_mounting_swing_position(mounting_en);

	return position;
}

// FUNCTION: 0x4d7ee0
int update_mounting_collision_with_barriers(ENTITY *mounting_en, VECTOR *desired_mounting_position)
{
	float delta[2];
	int collision_detected;
	VECTOR position;
	TRACK_BOUNDARY_LINE *lines;
	VECTOR intersection;
	int number_of_lines;
	CAR_ENTITY *car_raw;
	VECTOR new_position;
	float distance2;
	int loop;
	VECTOR normal;
	float distance1;
	VECTOR end;
	VECTOR start;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *target_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	car_raw = target_en->data;
	lines = get_track_boundary_lines(desired_mounting_position->x, desired_mounting_position->z, &number_of_lines);
	collision_detected = 0;
	position.x = car_raw->viewpoint.position.x;
	position.y = car_raw->viewpoint.position.y;
	position.z = car_raw->viewpoint.position.z;
	position.w = car_raw->viewpoint.position.w;
	new_position.x = desired_mounting_position->x;
	new_position.y = desired_mounting_position->y;
	new_position.z = desired_mounting_position->z;
	new_position.w = desired_mounting_position->w;
	start.x = 0.0f;
	start.y = 0.0f;
	start.z = 0.0f;
	start.w = 0.0f;
	end.x = 0.0f;
	end.y = 0.0f;
	end.z = 0.0f;
	end.w = 0.0f;
	position.y = 0.0f;
	new_position.y = 0.0f;
	for (loop = 0; loop < number_of_lines; loop++)
	{
		start.x = lines[loop].x;
		start.y = 0.0f;
		start.z = lines[loop].z;
		end.x = start.x;
		end.y = 0.0f;
		end.z = start.z;
		end.w = 0.0f;
		end.x += lines[loop].direction_x * lines[loop].length;
		end.z += lines[loop].direction_z * lines[loop].length;
		if (infinite_line_line_2d_intercept(start, end, position, new_position, &intersection, &distance1, &distance2))
		{
			if (distance1 >= 0.0f && distance1 <= 1.0f)
			{
				if (distance2 >= 0.0f && distance2 <= 1.0f)
				{
					delta[0] = start.x;
					delta[0] -= end.x;
					delta[1] = start.z;
					delta[1] -= end.z;
					normal.x = delta[1];
					normal.y = 0.0f;
					normal.z = -delta[0];
					normal.w = 0.0f;
					vector_xyz_safe_normalise_function(&normal, &normal);
					new_position.x = intersection.x;
					new_position.y = intersection.y;
					new_position.z = intersection.z;
					new_position.w = intersection.w;
					new_position.x += normal.x * 0.01f;
					new_position.y += normal.y * 0.01f;
					new_position.z += normal.z * 0.01f;
					new_position.w += normal.w * 0.01f;
					desired_mounting_position->x = new_position.x;
					desired_mounting_position->z = new_position.z;
					collision_detected = 1;
					break;
				}
			}
		}
	}
	return collision_detected;
}

// FUNCTION: 0x4d8140
void update_mounting_collision_with_cars(ENTITY *mounting_en, VECTOR *desired_mounting_position)
{
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	int player_index = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
	int loop;

	for (loop = 0; loop < 10; loop++)
	{
		LINKED_LIST *rigid_body_list = get_rigid_body_list(loop);
		LINKED_LIST_ELEMENT *list_element = rigid_body_list->first_element;

		while (list_element)
		{
			RIGID_BODY *rb = (RIGID_BODY *)(list_element + 1);
			int type = rb->en->type;

			if (type == ENTITY_TYPE_CAR)
				update_mounting_collision_with_car(player_index, rb, desired_mounting_position);
			list_element = list_element->next;
		}
	}
}

// FUNCTION: 0x4d81e0
void update_mounting_collision_with_car(int player_index, RIGID_BODY *rb, VECTOR *position)
{
	VECTOR new_position;
	COLLISION_SPHERE sphere;
	int data_2 = rb->data_2;

	if (data_2 != 1 || !rb->en)
		return;
	sphere.radius = 0.75f;
	sphere.data_14 = 0;
	sphere.position.x = position->x;
	sphere.position.y = position->y;
	sphere.position.z = position->z;
	sphere.position.w = position->w;
	if (collision_check_sphere_with_rigid_body(&sphere, rb, &new_position) == 1)
		set_mounting_car_translucency(player_index, rb, position, &new_position);
}

// FUNCTION: 0x4d8260
void set_mounting_car_translucency(int player_index, RIGID_BODY *rb, VECTOR *position, VECTOR *new_position)
{
	float translucency;
	float range = vector_xyz_range(new_position, position);
	int is_car = rb->en->type == ENTITY_TYPE_CAR;		/* never used, but it takes part in the register choice */

	translucency = 1.0f - range;
	translucency = CLAMP(translucency, 0.2f, 1.0f);
	{
		int index = player_index;

		((CAR_ENTITY *)rb->en->data)->mounting_translucency[index] = MIN(translucency, ((CAR_ENTITY *)rb->en->data)->translucency);
	}
}

// FUNCTION: 0x4d82f0
void overload_mounting_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_MOUNTING] = update_mounting_entity_fn;
}
