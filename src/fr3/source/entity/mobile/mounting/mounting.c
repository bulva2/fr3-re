/* Where a camera's mounting should be, for each way a camera can follow its subject. FR2's mounting.c holds other functions, so
   the names are ours. */

#include <string.h>
#include <entity.h>
#include <ent_data.h>
#include <debug.h>
#include <director.h>
#include <gameflow.h>
#include <matrix.h>
#include <misc3d.h>
#include <obj3d.h>
#include <vector.h>

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* MOUNTING_ENTITY's data_ac: follows its subject at a distance that grows with the speed */
typedef struct
{
	float distance;
	float maximum_distance;
	float distance_rate;
	float height;
	float height_rate;
	float distance_damping;
	float position_rate;
} MOUNTING_FOLLOW;

/* MOUNTING_ENTITY's data_c0 */
typedef struct
{
	float scale;
	VECTOR offset;
} MOUNTING_OFFSET;

/* MOUNTING_ENTITY's data_c4 */
typedef struct
{
	float limit;
	float rate;
	VECTOR position;
} MOUNTING_SWING;

extern float *get_object_3d_collision_bounds(object_3d_id_number id);
extern void get_3d_ground_elevation(VECTOR position, float *a, float *height, VECTOR *normal, void *terrain_cache);
extern VECTOR get_director_subject_position(ENTITY *subject);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_centre_line_from_param(float interpolant, int vertex, VECTOR *position);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void reinitialise_mounting_entity(ENTITY *mounting_en);
extern void update_mounting(ENTITY *mounting_en, int force);

VECTOR scale_artist_car_centric_mounting_animation(ENTITY *mounting_en, ENTITY *car_en, VECTOR position);
void add_mounting_subject_bound(ENTITY *mounting_en, ENTITY *subject_en, VECTOR *position, int axis, int side);
float get_mounting_follow_distance(ENTITY *mounting_en, ENTITY *subject_en);
ENTITY *get_mounting_default_camera(ENTITY *mounting_en);

/* The mounting's offset from its subject, turned to the subject's attitude. */

char *mounting_subject_binding_type_names[] =
{
	"MOUNTING_SUBJECT_BINDING_TYPE_INVALID",
	"MOUNTING_SUBJECT_BINDING_TYPE_MAX",
	"MOUNTING_SUBJECT_BINDING_TYPE_MIN"
};

// FUNCTION: 0x4d8300
VECTOR get_mounting_offset(ENTITY *mounting_en)
{
	VECTOR offset;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	offset.x = 0.0f;
	offset.y = 0.0f;
	offset.z = 0.0f;
	offset.w = 0.0f;
	offset = ((MOUNTING_ENTITY *)mounting_en->data)->offset;
	if (subject_en)
	{
		VIEWPOINT viewpoint;

		copy_matrix(&viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
		offset = scale_artist_car_centric_mounting_animation(mounting_en, subject_en, offset);
		multiply_3d_matrix_vector(&offset, &viewpoint, &offset);
	}
	return offset;
}

// FUNCTION: 0x4d83f0
VECTOR get_mounting_locked_position(ENTITY *mounting_en)
{
	ENTITY *subject_en;
	VECTOR position;
	VECTOR offset;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);

	position = ((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;
	subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	if (subject_en)
	{
		VECTOR centre = get_director_subject_position(subject_en);

		offset = ((MOUNTING_ENTITY *)mounting_en->data)->offset;
		offset = scale_artist_car_centric_mounting_animation(mounting_en, subject_en, offset);
		position.x = centre.x + offset.x;
		position.y = centre.y + offset.y;
		position.z = centre.z + offset.z;
		position.w = centre.w + offset.w;
	}
	return position;
}

/* Scales a mounting's offset by the size of the car, compared with a generic one's (scale_artist_car_centric_mounting_animation
   in FR2). */
// FUNCTION: 0x4d8500
VECTOR scale_artist_car_centric_mounting_animation(ENTITY *mounting_en, ENTITY *car_en, VECTOR position)
{
	VECTOR result;
	float this_height;
	float scale;
	float generic_width;
	float this_width;
	CAR_ENTITY *car_raw = car_en->data;
	float x_ratio;
	float magnitude;
	float *generic_bounding_box = get_object_3d_collision_bounds(get_object_3d_id_from_name(get_misc_3d_database_id(), "GENERIC_CAR"));
	float y_ratio;
	float generic_height;
	float generic_length;
	float z_ratio;
	float *this_bounding_box = get_object_3d_collision_bounds(car_raw->object_id);
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);

	if (((CAMERA_ENTITY *)camera_en->data)->sub_type == 5)
	{
		float distance;

		generic_width = generic_bounding_box[1] - generic_bounding_box[0];
		this_width = this_bounding_box[1] - this_bounding_box[0];
		this_height = this_bounding_box[3] - this_bounding_box[2];
		generic_height = generic_bounding_box[3] - generic_bounding_box[2];
		scale = ((MOUNTING_ENTITY *)mounting_en->data)->scale;
		magnitude = vector_xyz_magnitude(&position);
		distance = this_width * magnitude / generic_width;
		distance = generic_bounding_box[5] - this_bounding_box[5] + distance;
		vector_xyz_safe_normalise_given_magnitude_function(&result, &position, magnitude);
		y_ratio = this_height / generic_height * scale;
		x_ratio = (magnitude + distance) * 0.5f * scale;
		result.x *= x_ratio;
		result.y *= x_ratio;
		result.z *= x_ratio;
		result.w *= x_ratio;
		y_ratio *= position.y;
		result.y = y_ratio;
	}
	else
	{
		result.x = 0.0f;
		result.y = 0.0f;
		result.z = 0.0f;
		result.w = 0.0f;
		scale = ((MOUNTING_ENTITY *)mounting_en->data)->scale;
		generic_width = generic_bounding_box[1] - generic_bounding_box[0];
		x_ratio = (this_bounding_box[1] - this_bounding_box[0]) / generic_width * scale;
		generic_height = generic_bounding_box[3] - generic_bounding_box[2];
		y_ratio = (this_bounding_box[3] - this_bounding_box[2]) / generic_height * scale;
		generic_length = generic_bounding_box[5] - generic_bounding_box[4];
		z_ratio = (this_bounding_box[5] - this_bounding_box[4]) / generic_length * scale;
		result.x = position.x * x_ratio;
		result.y = position.y * y_ratio;
		result.z = position.z * z_ratio;
		result.w = 1.0f * position.w;
	}
	return result;
}

// FUNCTION: 0x4d86c0
VECTOR get_mounting_bound_position(ENTITY *mounting_en)
{
	VECTOR position;
	VECTOR offset;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	MOUNTING_SUBJECT_BINDING *binding = ((MOUNTING_ENTITY *)mounting_en->data)->subject_binding;
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	position = get_director_subject_position(subject_en);
	offset = get_mounting_offset(mounting_en);
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	if (binding->bind_x == 1)
		add_mounting_subject_bound(mounting_en, subject_en, &position, 0, binding->type);
	if (binding->bind_y == 1)
		add_mounting_subject_bound(mounting_en, subject_en, &position, 1, binding->type);
	if (binding->bind_z == 1)
		add_mounting_subject_bound(mounting_en, subject_en, &position, 2, binding->type);
	return position;
}

/* Moves a position to one side of the subject's bounding box: side 1 is the maximum, 2 the minimum. */
// FUNCTION: 0x4d87f0
void add_mounting_subject_bound(ENTITY *mounting_en, ENTITY *subject_en, VECTOR *position, int axis, int side)
{
	VECTOR offset;
	float *bounding_box = get_object_3d_collision_bounds(((CAR_ENTITY *)subject_en->data)->object_id);

	switch (axis)
	{
		case 0:
			offset = ((CAR_ENTITY *)subject_en->data)->viewpoint.xv;
			if (side == 1)
			{
				offset.x *= bounding_box[1];
				offset.y *= bounding_box[1];
				offset.z *= bounding_box[1];
				offset.w *= bounding_box[1];
			}
			if (side == 2)
			{
				offset.x *= bounding_box[0];
				offset.y *= bounding_box[0];
				offset.z *= bounding_box[0];
				offset.w *= bounding_box[0];
			}
			break;
		case 1:
			offset = ((CAR_ENTITY *)subject_en->data)->viewpoint.yv;
			if (side == 1)
			{
				offset.x *= bounding_box[3];
				offset.y *= bounding_box[3];
				offset.z *= bounding_box[3];
				offset.w *= bounding_box[3];
			}
			if (side == 2)
			{
				offset.x *= bounding_box[2];
				offset.y *= bounding_box[2];
				offset.z *= bounding_box[2];
				offset.w *= bounding_box[2];
			}
			break;
		case 2:
			offset = ((CAR_ENTITY *)subject_en->data)->viewpoint.zv;
			if (side == 1)
			{
				offset.x *= bounding_box[5];
				offset.y *= bounding_box[5];
				offset.z *= bounding_box[5];
				offset.w *= bounding_box[5];
			}
			if (side == 2)
			{
				offset.x *= bounding_box[4];
				offset.y *= bounding_box[4];
				offset.z *= bounding_box[4];
				offset.w *= bounding_box[4];
			}
			break;
		default:
			offset.x = 0.0f;
			offset.y = 0.0f;
			offset.z = 0.0f;
			offset.w = 0.0f;
			break;
	}
	position->x += offset.x;
	position->y += offset.y;
	position->z += offset.z;
	position->w += offset.w;
}

// FUNCTION: 0x4d8990
VECTOR get_mounting_follow_position(ENTITY *mounting_en)
{
	float time;
	MOUNTING_FOLLOW *follow;
	float distance;
	VECTOR locked_position;
	VECTOR delta;
	VECTOR movement;
	VECTOR target_delta;
	VECTOR target;
	float step;
	float delta_time;
	VECTOR centre;
	VECTOR offset;
	VECTOR position;

	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	follow = (MOUNTING_FOLLOW *)((MOUNTING_ENTITY *)mounting_en->data)->follow;
	position = ((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;
	target = get_director_subject_position(subject_en);
	offset = get_mounting_offset(mounting_en);
	target.x += offset.x;
	target.y += offset.y;
	target.z += offset.z;
	target.w += offset.w;
	delta_time = game_delta_time;
	time = CLAMP(delta_time, 0.0f, 0.1f);
	step = follow->position_rate * 2.332f * time;
	movement.x = target.x - position.x;
	movement.y = target.y - position.y;
	movement.z = target.z - position.z;
	movement.w = target.w - position.w;
	movement.x *= step;
	movement.y *= step;
	movement.z *= step;
	movement.w *= step;
	position.x += movement.x;
	position.y += movement.y;
	position.z += movement.z;
	position.w += movement.w;
	centre = get_director_subject_position(subject_en);
	delta.x = position.x - centre.x;
	delta.y = position.y - centre.y;
	delta.z = position.z - centre.z;
	delta.w = position.w - centre.w;
	target_delta.x = target.x - centre.x;
	target_delta.y = target.y - centre.y;
	target_delta.z = target.z - centre.z;
	target_delta.w = target.w - centre.w;
	distance = vector_xyz_magnitude(&target_delta);
	follow->distance = get_mounting_follow_distance(mounting_en, subject_en);
	distance += follow->distance;
	vector_xyz_safe_normalise_function(&delta, &delta);
	delta.x *= distance;
	delta.y *= distance;
	delta.z *= distance;
	delta.w *= distance;
	position.x = centre.x + delta.x;
	position.y = centre.y + delta.y;
	position.z = centre.z + delta.z;
	position.w = centre.w + delta.w;
	locked_position = get_mounting_locked_position(mounting_en);
	follow->height = (target.y - (locked_position.y + follow->height)) * time * follow->height_rate + follow->height;
	position.y = locked_position.y + follow->height;
	return position;
}

/* How far a following mounting falls behind at its subject's speed. */
// FUNCTION: 0x4d8cb0
float get_mounting_follow_distance(ENTITY *mounting_en, ENTITY *subject_en)
{
	float step;
	float distance;
	float rate;
	CAR_ENTITY *car_raw = subject_en->data;
	float speed = car_raw->speed;
	MOUNTING_FOLLOW *follow = (MOUNTING_FOLLOW *)((MOUNTING_ENTITY *)mounting_en->data)->follow;
	float maximum_speed = car_raw->max_speed;
	float ratio = speed / maximum_speed;

	step = follow->maximum_distance * ratio - follow->distance;
	rate = ratio * follow->distance_rate;
	distance = follow->distance;
	distance += step * game_delta_time * rate;
	distance -= game_delta_time * distance * follow->distance_damping;
	return MAX(0.0f, distance);
}

// FUNCTION: 0x4d8d40
VECTOR get_mounting_swing_position(ENTITY *mounting_en)
{
	VECTOR side;
	VECTOR result;
	VECTOR position;
	VECTOR delta;
	MOUNTING_SWING *swing;
	VECTOR centre;
	VECTOR offset;
	float dot;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	centre = get_director_subject_position(subject_en);
	side = ((CAR_ENTITY *)subject_en->data)->viewpoint.xv;
	swing = (MOUNTING_SWING *)((MOUNTING_ENTITY *)mounting_en->data)->swing;
	position = get_director_subject_position(subject_en);
	offset = get_mounting_offset(mounting_en);
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	delta.x = position.x - swing->position.x;
	delta.y = position.y - swing->position.y;
	delta.z = position.z - swing->position.z;
	delta.w = position.w - swing->position.w;
	delta.x = game_delta_time * swing->rate * delta.x;
	delta.y = game_delta_time * swing->rate * delta.y;
	delta.z = game_delta_time * swing->rate * delta.z;
	delta.w = game_delta_time * swing->rate * delta.w;
	swing->position.x += delta.x;
	swing->position.y += delta.y;
	swing->position.z += delta.z;
	swing->position.w += delta.w;
	delta.x = position.x - swing->position.x;
	delta.y = position.y - swing->position.y;
	delta.z = position.z - swing->position.z;
	delta.w = position.w - swing->position.w;
	dot = vector_xyz_dot_product_function(&delta, &side);
	dot = CLAMP(dot, -swing->limit, swing->limit);
	side.x *= dot;
	side.y *= dot;
	side.z *= dot;
	side.w *= dot;
	result.x = position.x + side.x;
	result.y = position.y + side.y;
	result.z = position.z + side.z;
	result.w = position.w + side.w;
	delta.x = result.x - centre.x;
	delta.y = result.y - centre.y;
	delta.z = result.z - centre.z;
	delta.w = result.w - centre.w;
	vector_xyz_safe_normalise_function(&delta, &delta);
	offset = ((MOUNTING_ENTITY *)mounting_en->data)->offset;
	result.x = delta.x * offset.z + centre.x;
	result.y = delta.y * offset.z + centre.y;
	result.z = delta.z * offset.z + centre.z;
	result.w = delta.w * offset.z + centre.w;
	return result;
}

/* Moves from where the mounting is to where the default camera's is. */
// FUNCTION: 0x4d9020
VECTOR get_mounting_transition_position(ENTITY *mounting_en)
{
	float time;
	VECTOR position;
	float time_length;
	VECTOR delta;
	VECTOR target;
	float step;
	float *rate = ((MOUNTING_ENTITY *)mounting_en->data)->transition;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *default_camera_en = get_mounting_default_camera(mounting_en);
	ENTITY *default_mounting_en = fn_get_entity_first_child[default_camera_en->type][LIST_TYPE_CAMERA_MOUNTING](default_camera_en, LIST_TYPE_CAMERA_MOUNTING);

	position = ((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;
	reinitialise_mounting_entity(default_mounting_en);
	update_mounting(default_mounting_en, 1);
	target = ((MOUNTING_ENTITY *)default_mounting_en->data)->viewpoint.position;
	time = ((CAMERA_ENTITY *)camera_en->data)->current_time;
	time_length = ((CAMERA_ENTITY *)camera_en->data)->time_length;
	step = time / time_length * *rate;
	delta.x = target.x - position.x;
	delta.y = target.y - position.y;
	delta.z = target.z - position.z;
	delta.w = target.w - position.w;
	if (time <= time_length)
	{
		delta.x *= step;
		delta.y *= step;
		delta.z *= step;
		delta.w *= step;
		position.x += delta.x;
		position.y += delta.y;
		position.z += delta.z;
		position.w += delta.w;
	}
	return position;
}

// FUNCTION: 0x4d9190
ENTITY *get_mounting_default_camera(ENTITY *mounting_en)
{
	int camera_type;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	int group = get_director_default_camera_group(director_en);

	switch (group)
	{
		case 1:
		case 3:
			camera_type = 3;
			break;
		case 2:
			camera_type = 2;
			break;
		default:
			camera_type = 0;
#line 849 "\fr3\source\entity\mobile\mounting\mounting.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("MOUNTING: Invalid GAMEDATA_DEFAULT_CAMERA_TYPE %d", group);
			break;
	}
	return get_next_director_camera_in_groups(director_en, NULL, &camera_type, 1);
}

// FUNCTION: 0x4d9240
VECTOR get_mounting_track_position(ENTITY *mounting_en)
{
	VECTOR offset;
	float *move;
	int vertex;
	float interpolant;
	VECTOR position;

	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
	position.w = 0.0f;
	move = ((MOUNTING_ENTITY *)mounting_en->data)->track_move;
	interpolant = move[0] + move[1];		/* the start and the way since then */
	if (interpolant > 1.0f)
		interpolant = interpolant + -1.0f;
	else if (interpolant < 0.0f)
		interpolant += 1.0f;
	((MOUNTING_ENTITY *)mounting_en->data)->total_interpolant = interpolant;
	vertex = calc_current_vertex(interpolant, 0);
	get_position_on_centre_line_from_param(interpolant, vertex, &position);
	offset = get_mounting_offset(mounting_en);
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	return position;
}

// FUNCTION: 0x4d9310
VECTOR get_mounting_previous_camera_position(ENTITY *mounting_en)
{
	VECTOR offset;
	VECTOR position;
	MOUNTING_OFFSET *data;
	VECTOR extra_offset;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera_en, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	ENTITY *previous_camera_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_CAMERA_HISTORY](director_en, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
	ENTITY *previous_mounting_en = fn_get_entity_first_child[previous_camera_en->type][LIST_TYPE_CAMERA_MOUNTING](previous_camera_en, LIST_TYPE_CAMERA_MOUNTING);

	data = (MOUNTING_OFFSET *)((MOUNTING_ENTITY *)mounting_en->data)->blend;
	position = get_director_subject_position(subject_en);
	offset = get_mounting_offset(previous_mounting_en);
	position.x += offset.x;
	position.y += offset.y;
	position.z += offset.z;
	position.w += offset.w;
	extra_offset.x = data->offset.x * data->scale;
	extra_offset.y = data->offset.y * data->scale;
	extra_offset.z = data->offset.z * data->scale;
	extra_offset.w = data->offset.w * data->scale;
	position.x += extra_offset.x;
	position.y += extra_offset.y;
	position.z += extra_offset.z;
	position.w += extra_offset.w;
	return position;
}

// FUNCTION: 0x4d9480
VECTOR get_mounting_side_position(ENTITY *mounting_en)
{
	VECTOR offset;
	VECTOR position;
	VECTOR centre;
	VECTOR side;
	VECTOR forward;
	ENTITY *camera_en = fn_get_entity_parent[mounting_en->type][LIST_TYPE_CAMERA_MOUNTING](mounting_en, LIST_TYPE_CAMERA_MOUNTING);
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	ENTITY *subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

	centre = get_director_subject_position(subject_en);
	side = ((CAR_ENTITY *)subject_en->data)->viewpoint.xv;
	forward = ((CAR_ENTITY *)subject_en->data)->viewpoint.zv;
	offset = ((MOUNTING_ENTITY *)mounting_en->data)->offset;
	side.x *= offset.x;
	side.y *= offset.x;
	side.z *= offset.x;
	side.w *= offset.x;
	forward.x *= offset.z;
	forward.y *= offset.z;
	forward.z *= offset.z;
	forward.w *= offset.z;
	position.x = centre.x + side.x;
	position.y = centre.y + side.y;
	position.z = centre.z + side.z;
	position.w = centre.w + side.w;
	position.x += forward.x;
	position.y += forward.y;
	position.z += forward.z;
	position.w += forward.w;
	position.y = offset.y + centre.y;
	return position;
}

/* Keeps a mounting above the ground. */
// FUNCTION: 0x4d9600
void keep_mounting_above_ground(ENTITY *mounting_en)
{
	VECTOR normal;
	float height;
	VECTOR *position = &((MOUNTING_ENTITY *)mounting_en->data)->viewpoint.position;
	float y = position->y;
	float minimum;

	get_3d_ground_elevation(*position, &height, &height, &normal, NULL);
	minimum = height + 0.4f;
	if (y < minimum)
		y = minimum;
	position->y = y;
}

/* The scale of a mounting's offset for one subject. */
// FUNCTION: 0x4d9670
float get_mounting_subject_scale(ENTITY *mounting_en, ENTITY *subject_en)
{
	float scale = 1.0f;
	MOUNTING_ENTITY *raw = mounting_en->data;
	MOUNTING_SUBJECT_SCALE *subject_scale = raw->subject_scales;

	if (subject_scale)
	{
		char *car = (char *)((CAR_ENTITY *)subject_en->data)->car_data;
		int number_of_subject_scales = raw->number_of_subject_scales;
		int loop;

		for (loop = 0; loop < number_of_subject_scales; loop++, subject_scale++)
		{
			if (!strcmp(subject_scale->name, car + 3))
			{
				scale = subject_scale->scale;
				break;
			}
		}
	}
	return scale;
}

// FUNCTION: 0x4d96e0
void set_mounting_shake_speed(ENTITY *mounting_en, float time)
{
	CAMERA_SHAKE *shake = ((MOUNTING_ENTITY *)mounting_en->data)->shake;

	if (shake)
		shake->speed = time;
}
