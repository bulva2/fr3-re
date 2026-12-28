/* Object 356 (probably \fr3\source\entity\mobile\camera\ca_updt.c): moves the cameras each frame. They follow their mounting and look
   at a focus position (with springs and a shake), play back an animation, or are turned by hand. Names from FR2 where it has the
   function, ours otherwise. */

#include <math.h>
#include <entity.h>
#include <ent_data.h>
#include <frametime.h>
#include <gameflow.h>
#include <matrix.h>
#include <random.h>
#include <vector.h>
#include <3dcamera.h>

#define DEG(angle) ((angle) * 57.29578f)
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define RANDOM_NUMBER() (((game_random_number_seed = game_random_number_seed * 1103515245 + 12345) >> 16) & 0x7fff)

/* CAMERA_ENTITY's data_b4: a camera turned by hand */
typedef struct
{
	float field_of_view;
	int data_4;
	float heading;
	float pitch;
	float roll;
} CAMERA_FREE_LOOK;

/* CAMERA_ENTITY's data_e8 */
typedef struct
{
	int state;
	float time_limit;
	float time;
} CAMERA_FOCUS_TIMER;

extern void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void orthonormalize_3d_matrix(VIEWPOINT *attitude);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void calculate_camera_attitude(ENTITY *camera_en, VECTOR *focus, VIEWPOINT *viewpoint);
extern VECTOR get_camera_focus_position(ENTITY *camera_en);
extern VECTOR get_camera_position_towards_next_camera(ENTITY *camera_en);
extern VECTOR get_camera_blend_focus_position(ENTITY *camera_en);
extern float get_camera_subjects_view_angle(ENTITY *camera_en);

void update_camera(ENTITY *camera_en, float time);
void update_camera_control(ENTITY *camera_en);
void update_camera_attitude(ENTITY *camera_en);
void update_camera_fov_angle(ENTITY *camera_en);
void update_animated_camera(ENTITY *camera_en);
void update_animated_camera_attitude(ENTITY *camera_en);
void update_animated_camera_fov_angle(ENTITY *camera_en);
void update_free_look_camera(ENTITY *camera_en);
void update_camera_position_from_mounting(ENTITY *camera_en);
VECTOR get_updated_camera_focus_position(ENTITY *camera_en, VECTOR position);
VECTOR get_updated_camera_transition_focus_position(ENTITY *camera_en);
VECTOR get_updated_camera_timed_focus_position(ENTITY *camera_en);
VECTOR get_updated_camera_blend_focus_position(ENTITY *camera_en);
VECTOR get_updated_camera_xyz_controlled_focus_position(ENTITY *camera_en, VECTOR desired_position);
void update_camera_shake(ENTITY *camera_en);
void set_camera_shake_target(ENTITY *camera_en);

// FUNCTION: 0x4d4050
void update_camera_entity_fn(ENTITY *camera_en)
{
	float time = game_delta_time;

	update_camera(camera_en, time);
}

// FUNCTION: 0x4d4070
void update_camera(ENTITY *camera_en, float time)
{
	ENTITY *mounting_en = fn_get_entity_first_child[camera_en->type][LIST_TYPE_CAMERA_MOUNTING](camera_en, LIST_TYPE_CAMERA_MOUNTING);
	CAMERA_ENTITY *raw;
	float current_time;

	fn_update_entity[mounting_en->type](mounting_en);
	raw = camera_en->data;
	current_time = raw->current_time;
	current_time += time;
	raw->current_time = current_time;
	update_camera_position_from_mounting(camera_en);
	raw = camera_en->data;
	if (raw->free_look)
		update_free_look_camera(camera_en);
	else if (raw->camera_data)
		update_animated_camera(camera_en);
	else
		update_camera_control(camera_en);
}

// FUNCTION: 0x4d4110
void update_camera_control(ENTITY *camera_en)
{
	update_camera_attitude(camera_en);
	update_camera_fov_angle(camera_en);
}

// FUNCTION: 0x4d4130
void update_camera_attitude(ENTITY *camera_en)
{
	VIEWPOINT viewpoint;
	VECTOR position;
	VECTOR focus;
	VECTOR desired_position = get_camera_focus_position(camera_en);
	CAMERA_SHAKE *shake = ((CAMERA_ENTITY *)camera_en->data)->shake;

	if (shake && shake->enabled == 1)
	{
		update_camera_shake(camera_en);
		desired_position.x += shake->offset.x;
		desired_position.y += shake->offset.y;
		desired_position.z += shake->offset.z;
		desired_position.w += shake->offset.w;
	}
	focus = get_updated_camera_focus_position(camera_en, desired_position);
	calculate_camera_attitude(camera_en, &focus, &viewpoint);
	position = ((CAMERA_ENTITY *)camera_en->data)->viewpoint.position;
	viewpoint.position.x = position.x;
	viewpoint.position.y = position.y;
	viewpoint.position.z = position.z;
	viewpoint.position.w = position.w;
	orthonormalize_3d_matrix(&viewpoint);
	copy_matrix(&((CAMERA_ENTITY *)camera_en->data)->viewpoint, &viewpoint);
}

// FUNCTION: 0x4d4210
void update_camera_fov_angle(ENTITY *camera_en)
{
	float field_of_view;
	float result;
	struct CAMERA_DATA_STRUCT *camera_data;

	switch (((CAMERA_ENTITY *)camera_en->data)->sub_type)
	{
		case 2:
		case 14:
			field_of_view = get_camera_subjects_view_angle(camera_en);
			break;
		default:
			field_of_view = ((CAMERA_ENTITY *)camera_en->data)->field_of_view;
			break;
	}
	field_of_view = MAX(5.0f, field_of_view);
	result = field_of_view;
	camera_data = ((CAMERA_ENTITY *)camera_en->data)->camera_data;
	if (camera_data)
	{
		float maximum;
		float minimum = get_object_3d_camera_min_field_of_view_in_radians(camera_data);

		maximum = get_object_3d_camera_max_field_of_view_in_radians(camera_data);
		minimum = DEG(minimum);
		maximum = DEG(maximum);
		result = CLAMP(field_of_view, minimum, maximum);
	}
	((CAMERA_ENTITY *)camera_en->data)->field_of_view = result;
}

// FUNCTION: 0x4d4300
void update_animated_camera(ENTITY *camera_en)
{
	CAMERA_ENTITY *raw = camera_en->data;
	struct CAMERA_DATA_STRUCT *camera_data = raw->camera_data;
	float time_length = raw->time_length;
	float current_time = raw->current_time;

	current_time = CLAMP(current_time, 0.0f, time_length);
	if (!get_object_3d_camera_zoom_control(camera_data))
		update_animated_camera_fov_angle(camera_en);
	else
		update_camera_fov_angle(camera_en);
	if (!get_object_3d_camera_orientation_control(camera_data))
		update_animated_camera_attitude(camera_en);
	else
		update_camera_attitude(camera_en);
}

// FUNCTION: 0x4d4380
void update_animated_camera_attitude(ENTITY *camera_en)
{
	VECTOR position;
	VIEWPOINT result;
	VIEWPOINT viewpoint;
	ENTITY *director_en;
	ENTITY *subject_en;
	CAMERA_ENTITY *raw = camera_en->data;
	int sub_type = raw->sub_type;
	struct CAMERA_DATA_STRUCT *camera_data = raw->camera_data;
	float current_time = raw->current_time;

	get_object_3d_camera_viewpoint(camera_data, current_time, &viewpoint);
	director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	subject_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	if (sub_type == 1 && subject_en)
	{
		VIEWPOINT subject_viewpoint;

		copy_matrix(&subject_viewpoint, &((CAR_ENTITY *)subject_en->data)->viewpoint);
		multiply_3d_matrix_matrix(&viewpoint, &viewpoint, &subject_viewpoint);
	}
	position = ((CAMERA_ENTITY *)camera_en->data)->viewpoint.position;
	result.xv.x = viewpoint.xv.x;
	result.xv.y = viewpoint.xv.y;
	result.xv.z = viewpoint.xv.z;
	result.xv.w = viewpoint.xv.w;
	result.yv.x = viewpoint.yv.x;
	result.yv.y = viewpoint.yv.y;
	result.yv.z = viewpoint.yv.z;
	result.yv.w = viewpoint.yv.w;
	result.zv.x = viewpoint.zv.x;
	result.zv.y = viewpoint.zv.y;
	result.zv.z = viewpoint.zv.z;
	result.zv.w = viewpoint.zv.w;
	result.position.x = position.x;
	result.position.y = position.y;
	result.position.z = position.z;
	result.position.w = position.w;
	copy_matrix(&((CAMERA_ENTITY *)camera_en->data)->viewpoint, &result);
	orthonormalize_3d_matrix(&result);
}

// FUNCTION: 0x4d4510
void update_animated_camera_fov_angle(ENTITY *camera_en)
{
	VIEWPOINT viewpoint;
	CAMERA_ENTITY *raw = camera_en->data;
	struct CAMERA_DATA_STRUCT *camera_data = raw->camera_data;
	float current_time = raw->current_time;
	float field_of_view = DEG(get_object_3d_camera_viewpoint(camera_data, current_time, &viewpoint));

	((CAMERA_ENTITY *)camera_en->data)->field_of_view = field_of_view;
}

// FUNCTION: 0x4d4560
void update_free_look_camera(ENTITY *camera_en)
{
	VIEWPOINT result;
	VIEWPOINT rotation;
	VIEWPOINT viewpoint;
	VECTOR axis;
	float heading;
	float pitch;
	float roll;
	CAMERA_ENTITY *raw = camera_en->data;
	CAMERA_FREE_LOOK *free_look = raw->free_look;

	heading = free_look->heading;
	pitch = free_look->pitch;
	copy_matrix(&viewpoint, &raw->viewpoint);
	axis.x = 0.0f;
	axis.y = 1.0f;
	axis.z = 0.0f;
	axis.w = 0.0f;
	get_4d_arbitrary_rotation_matrix(&rotation, &axis, -heading);
	multiply_4d_matrix_matrix(&result, &rotation, &viewpoint);
	copy_matrix(&viewpoint, &result);
	axis.x = 1.0f;
	axis.y = 0.0f;
	axis.z = 0.0f;
	axis.w = 0.0f;
	get_4d_arbitrary_rotation_matrix(&rotation, &axis, -pitch);
	multiply_4d_matrix_matrix(&result, &rotation, &viewpoint);
	copy_matrix(&viewpoint, &result);
	axis.x = 0.0f;
	axis.y = 0.0f;
	axis.z = 1.0f;
	axis.w = 0.0f;
	roll = (float)atan2(-viewpoint.xv.y, viewpoint.yv.y);
	get_4d_arbitrary_rotation_matrix(&rotation, &axis, -roll);
	multiply_4d_matrix_matrix(&result, &rotation, &viewpoint);
	copy_matrix(&viewpoint, &result);
	roll = free_look->roll;
	axis.x = 0.0f;
	axis.y = 0.0f;
	axis.z = 1.0f;
	axis.w = 0.0f;
	get_4d_arbitrary_rotation_matrix(&rotation, &axis, roll);
	multiply_4d_matrix_matrix(&result, &rotation, &viewpoint);
	copy_matrix(&viewpoint, &result);
	orthonormalize_3d_matrix(&viewpoint);
	copy_matrix(&((CAMERA_ENTITY *)camera_en->data)->viewpoint, &viewpoint);
	free_look->heading = 0.0f;
	free_look->pitch = 0.0f;
	((CAMERA_ENTITY *)camera_en->data)->field_of_view = free_look->field_of_view;
}

// FUNCTION: 0x4d4710
void update_camera_position_from_mounting(ENTITY *camera_en)
{
	ENTITY *mounting_en = fn_get_entity_first_child[camera_en->type][LIST_TYPE_CAMERA_MOUNTING](camera_en, LIST_TYPE_CAMERA_MOUNTING);
	VECTOR *position = &((CAMERA_ENTITY *)mounting_en->data)->viewpoint.position;

	((CAMERA_ENTITY *)camera_en->data)->viewpoint.position = *position;
}

// FUNCTION: 0x4d4780
VECTOR get_updated_camera_focus_position(ENTITY *camera_en, VECTOR position)
{
	VECTOR focus;

	switch (((CAMERA_ENTITY *)camera_en->data)->sub_type)
	{
		case 2:
		case 14:
			focus = get_updated_camera_xyz_controlled_focus_position(camera_en, position);
			break;
		case 7:
			focus = get_updated_camera_transition_focus_position(camera_en);
			break;
		case 8:
			focus = get_updated_camera_timed_focus_position(camera_en);
			break;
		case 11:
			focus = get_updated_camera_blend_focus_position(camera_en);
			break;
		default:
			focus.x = position.x;
			focus.y = position.y;
			focus.z = position.z;
			focus.w = position.w;
			break;
	}
	((CAMERA_ENTITY *)camera_en->data)->focus = focus;
	return focus;
}

// FUNCTION: 0x4d4830
VECTOR get_updated_camera_transition_focus_position(ENTITY *camera_en)
{
	VECTOR focus = get_camera_position_towards_next_camera(camera_en);

	return focus;
}

// FUNCTION: 0x4d4860
VECTOR get_updated_camera_timed_focus_position(ENTITY *camera_en)
{
	VECTOR focus;
	CAMERA_FOCUS_TIMER *timer = (CAMERA_FOCUS_TIMER *)((CAMERA_ENTITY *)camera_en->data)->focus_timer;

	if (timer->state == 2)
	{
		timer->time += frame_time;
		if (timer->time > timer->time_limit)
			timer->state = 1;
	}
	focus = get_camera_focus_position(camera_en);
	return focus;
}

// FUNCTION: 0x4d48c0
VECTOR get_updated_camera_blend_focus_position(ENTITY *camera_en)
{
	float *time = ((CAMERA_ENTITY *)camera_en->data)->blend;
	VECTOR focus = get_camera_blend_focus_position(camera_en);

	if (*time > 0.0f)
	{
		*time -= 1.0f * game_delta_time;
		*time = MAX(*time, 0.0f);
	}
	return focus;
}

// FUNCTION: 0x4d4930
VECTOR get_updated_camera_xyz_controlled_focus_position(ENTITY *camera_en, VECTOR desired_position)
{
	VECTOR focus;
	VECTOR delta;
	VECTOR damping;
	VECTOR acceleration;
	float stiffness;
	float time;
	float damp;
	ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
	VECTOR *velocity;

	focus = ((CAMERA_ENTITY *)camera_en->data)->focus;
	velocity = &((CAMERA_ENTITY *)camera_en->data)->velocity;
	stiffness = ((DIRECTOR_ENTITY *)director_en->data)->camera_stiffness;
	damp = ((DIRECTOR_ENTITY *)director_en->data)->camera_damping;
	time = game_delta_time;
	delta.x = desired_position.x - focus.x;
	delta.y = desired_position.y - focus.y;
	delta.z = desired_position.z - focus.z;
	delta.w = desired_position.w - focus.w;
	if (vector_xyz_magnitude(&delta) > 5.0f)
	{
		focus.x = desired_position.x;
		focus.y = desired_position.y;
		focus.z = desired_position.z;
		focus.w = desired_position.w;
	}
	else
	{
		acceleration.x = delta.x * stiffness;
		acceleration.y = delta.y * stiffness;
		acceleration.z = delta.z * stiffness;
		acceleration.w = delta.w * stiffness;
		damping.x = velocity->x * damp;
		damping.y = velocity->y * damp;
		damping.z = velocity->z * damp;
		damping.w = velocity->w * damp;
		acceleration.x -= damping.x;
		acceleration.y -= damping.y;
		acceleration.z -= damping.z;
		acceleration.w -= damping.w;
		velocity->x += acceleration.x * time;
		velocity->y += acceleration.y * time;
		velocity->z += acceleration.z * time;
		velocity->w += acceleration.w * time;
		focus.x += velocity->x * time;
		focus.y += velocity->y * time;
		focus.z += velocity->z * time;
		focus.w += velocity->w * time;
	}
	return focus;
}

// FUNCTION: 0x4d4af0
void update_camera_shake(ENTITY *camera_en)
{
	VECTOR delta;
	float step;
	CAMERA_SHAKE *shake = ((CAMERA_ENTITY *)camera_en->data)->shake;

	if (shake->time > shake->period)
		set_camera_shake_target(camera_en);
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
}

// FUNCTION: 0x4d4bb0
void set_camera_shake_target(ENTITY *camera_en)
{
	VIEWPOINT viewpoint;
	int positive;
	CAMERA_ENTITY *raw = camera_en->data;
	CAMERA_SHAKE *shake = raw->shake;

	copy_matrix(&viewpoint, &raw->viewpoint);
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

// FUNCTION: 0x4d4d00
void overload_camera_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_CAMERA] = update_camera_entity_fn;
}
