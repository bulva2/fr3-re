/* \fr3\source\entity\mobile\vehicle\ghost\gh_updt.c (name after FR2's file): records the player's car as a list of
   positions and rotations, and moves the ghost car along the recorded ones. update_entity_fn and
   overload_ghost_update_functions are FR2's names, the others ours. */

#include <app3d.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <vector.h>
#include <matrix.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

extern void convert_quaternion_to_matrix(VIEWPOINT *viewpoint, VECTOR *rotation);
extern void convert_matrix_to_quaternion(VECTOR *rotation, VIEWPOINT *viewpoint);
extern void slerp_quaternion(VECTOR *result, VECTOR *from, VECTOR *to, float t);
extern double vector_xyz_sqr_range(VECTOR *a, VECTOR *b);
extern void animate_ghost_object(ENTITY *ghost, float progress);

static void start_ghost_playback_key(ENTITY *en);
void record_ghost_key(ENTITY *en);
static void update_ghost_playback(ENTITY *en);
static void update_ghost_translucency(ENTITY *en);

// FUNCTION: 0x4e2770
void update_ghost_entity_fn(ENTITY *en)
{
	ENTITY *car_en = fn_get_entity_parent[en->type][LIST_TYPE_GHOST](en, LIST_TYPE_GHOST);
	GHOST_ENTITY *raw = en->data;

	if (((CAR_ENTITY *)car_en->data)->total_interpolant >= 0.0f)
	{
		float record_timer = raw->record_timer;
		int record_index = raw->record_index;

		if (raw->next_record_time <= record_timer && record_index < NUMBER_OF_GHOST_KEYS)
			record_ghost_key(en);
		{
			GHOST_ENTITY *data = en->data;
			float timer = data->lap_time;

			timer += game_delta_time;
			data->lap_time = timer;
		}
		record_timer += game_delta_time;
		((GHOST_ENTITY *)en->data)->record_timer = record_timer;
	}
	if (raw->playback_valid && raw->playback_active)
	{
		GHOST_ENTITY *data = en->data;
		int playback_index;
		int number_of_keys;
		float playback_timer;

		playback_index = data->playback_index;
		playback_timer = data->playback_timer;
		playback_timer += game_delta_time;
		data->playback_timer = playback_timer;
		number_of_keys = ((GHOST_ENTITY *)en->data)->number_of_playback_keys;
		if (playback_timer >= raw->playback_time[playback_index + 1])
		{
			while (playback_timer >= raw->playback_time[playback_index + 1])
			{
				playback_index++;
				((GHOST_ENTITY *)en->data)->playback_index = playback_index;
				if (playback_index > number_of_keys - 2)
				{
					raw->playback_active = 0;
					return;
				}
			}
			start_ghost_playback_key(en);
		}
		update_ghost_playback(en);
		update_ghost_translucency(en);
	}
	else
		((OBJECT_3D_INSTANCE *)((GHOST_ENTITY *)en->data)->object)->visible = 0;
}

/* the spline from this key to the next */
// FUNCTION: 0x4e28e0
static void start_ghost_playback_key(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;
	int index = raw->playback_index;
	VECTOR previous;
	VECTOR from;
	VECTOR to;
	VECTOR next;
	VECTOR from_tangent;
	VECTOR to_tangent;

	convert_quaternion_to_matrix(&raw->next_viewpoint, &raw->playback_rotation[index + 1]);
	raw->next_viewpoint.position.x = raw->playback_position[index + 1].x;
	raw->next_viewpoint.position.y = raw->playback_position[index + 1].y;
	raw->next_viewpoint.position.z = raw->playback_position[index + 1].z;
	raw->next_viewpoint.position.w = raw->playback_position[index + 1].w;
	previous.x = raw->playback_position[index - 1].x;
	previous.y = raw->playback_position[index - 1].y;
	previous.z = raw->playback_position[index - 1].z;
	previous.w = raw->playback_position[index - 1].w;
	from.x = raw->playback_position[index].x;
	from.y = raw->playback_position[index].y;
	from.z = raw->playback_position[index].z;
	from.w = raw->playback_position[index].w;
	to.x = raw->playback_position[index + 1].x;
	to.y = raw->playback_position[index + 1].y;
	to.z = raw->playback_position[index + 1].z;
	to.w = raw->playback_position[index + 1].w;
	next.x = raw->playback_position[index + 2].x;
	next.y = raw->playback_position[index + 2].y;
	next.z = raw->playback_position[index + 2].z;
	next.w = raw->playback_position[index + 2].w;
	from_tangent.x = to.x - previous.x;
	from_tangent.y = to.y - previous.y;
	from_tangent.z = to.z - previous.z;
	from_tangent.w = to.w - previous.w;
	from_tangent.x *= 0.5f;
	from_tangent.y *= 0.5f;
	from_tangent.z *= 0.5f;
	from_tangent.w *= 0.5f;
	to_tangent.x = next.x - from.x;
	to_tangent.y = next.y - from.y;
	to_tangent.z = next.z - from.z;
	to_tangent.w = next.w - from.w;
	to_tangent.x *= 0.5f;
	to_tangent.y *= 0.5f;
	to_tangent.z *= 0.5f;
	to_tangent.w *= 0.5f;
	raw->spline[0].x = from.x;
	raw->spline[0].y = from.y;
	raw->spline[0].z = from.z;
	raw->spline[0].w = from.w;
	raw->spline[1].x = to.x;
	raw->spline[1].y = to.y;
	raw->spline[1].z = to.z;
	raw->spline[1].w = to.w;
	raw->spline[2].x = from_tangent.x;
	raw->spline[2].y = from_tangent.y;
	raw->spline[2].z = from_tangent.z;
	raw->spline[2].w = from_tangent.w;
	raw->spline[3].x = to_tangent.x;
	raw->spline[3].y = to_tangent.y;
	raw->spline[3].z = to_tangent.z;
	raw->spline[3].w = to_tangent.w;
}

// FUNCTION: 0x4e2ad0
void record_ghost_key(ENTITY *en)
{
	ENTITY *car_en = fn_get_entity_parent[en->type][LIST_TYPE_GHOST](en, LIST_TYPE_GHOST);
	GHOST_ENTITY *raw = en->data;
	float record_timer = raw->record_timer;
	int record_index = raw->record_index;
	VIEWPOINT viewpoint;

	copy_matrix(&viewpoint, &((CAR_ENTITY *)car_en->data)->viewpoint);
	raw->record_position[record_index].x = viewpoint.position.x;
	raw->record_position[record_index].y = viewpoint.position.y;
	raw->record_position[record_index].z = viewpoint.position.z;
	raw->record_position[record_index].w = viewpoint.position.w;
	convert_matrix_to_quaternion(&raw->record_rotation[record_index], &viewpoint);
	raw->record_time[record_index] = record_timer;
	record_index++;
	((GHOST_ENTITY *)en->data)->record_index = record_index;
	{
		GHOST_ENTITY *data = en->data;
		float time = data->next_record_time;

		time += 0.5f;
		data->next_record_time = time;
	}
}

// FUNCTION: 0x4e2ba0
static void update_ghost_playback(ENTITY *en)
{
	GHOST_ENTITY *raw = en->data;
	float playback_length;
	float playback_timer;
	float progress;
	int index;
	float next_tangent_weight;
	float progress3;
	float progress2;
	float position_weight;
	float next_position_weight;
	float time;
	float tangent_weight;
	VECTOR rotation;
	VECTOR weights;
	VECTOR position;

	playback_timer = raw->playback_timer;
	index = raw->playback_index;
	playback_length = raw->playback_time[index + 1] - raw->playback_time[index];
	time = playback_timer - raw->playback_time[index];
	progress = time / playback_length;
	slerp_quaternion(&rotation, &raw->playback_rotation[index], &raw->playback_rotation[index + 1], progress);
	convert_quaternion_to_matrix(&raw->playback_viewpoint, &rotation);
	progress2 = progress * progress;
	progress3 = progress2 * progress;
	position_weight = 2.0f * progress3 - 3.0f * progress2 + 1.0f;
	next_position_weight = -2.0f * progress3 + 3.0f * progress2;
	tangent_weight = progress3 - 2.0f * progress2 + progress;
	next_tangent_weight = progress3 - progress2;
	weights.x = position_weight;
	weights.y = next_position_weight;
	weights.z = tangent_weight;
	weights.w = next_tangent_weight;
	multiply_4d_matrix_vector(&position, raw->spline, &weights);
	raw->playback_viewpoint.position.x = position.x;
	raw->playback_viewpoint.position.y = position.y;
	raw->playback_viewpoint.position.z = position.z;
	raw->playback_viewpoint.position.w = position.w;
	animate_ghost_object(en, progress);
	copy_matrix(&((GHOST_ENTITY *)en->data)->viewpoint, &raw->playback_viewpoint);
}

/* fades the ghost out near the player's car, and in and out at the ends */
// FUNCTION: 0x4e2cd0
static void update_ghost_translucency(ENTITY *en)
{
	ENTITY *car_en = fn_get_entity_parent[en->type][LIST_TYPE_GHOST](en, LIST_TYPE_GHOST);
	GHOST_ENTITY *raw = en->data;
	float playback_timer;
	int playback_index;
	float range;
	OBJECT_3D_INSTANCE *inst3d_ghost;
	VECTOR car_position;
	float progress;
	float distance_translucency;
	float distance;
	float translucency;
	float time_translucency;
	int number_of_keys;

	inst3d_ghost = (OBJECT_3D_INSTANCE *)raw->object;
	translucency = 0.0f;
	playback_index = raw->playback_index;
	if (playback_index > 0)
	{
		VECTOR ghost_position;

		car_position = ((CAR_ENTITY *)car_en->data)->viewpoint.position;
		ghost_position = ((GHOST_ENTITY *)en->data)->viewpoint.position;
		range = (float)vector_xyz_sqr_range(&car_position, &ghost_position);
		range -= 16.0;
		distance = range / 400.0f;
		distance_translucency = CLAMP(distance, 0.0f, 1.0f) * 200.0f;
		progress = 1.0f;
		playback_timer = ((GHOST_ENTITY *)en->data)->playback_timer;
		number_of_keys = ((GHOST_ENTITY *)en->data)->number_of_playback_keys;
		if (playback_index == 1)
			progress = (playback_timer - raw->playback_time[1]) / (raw->playback_time[2] - raw->playback_time[1]);
		else if (playback_index == number_of_keys - 2)
			progress = 1.0f - (playback_timer - raw->playback_time[number_of_keys - 2]) / 0.5f;
		time_translucency = CLAMP(progress, 0.0f, 1.0f) * 200.0f;
		distance_translucency = MIN(distance_translucency, time_translucency);
		translucency = distance_translucency / 255.0f;
		inst3d_ghost->visible = 1;
	}
	else
		inst3d_ghost->visible = 0;
	set_application_car_object_translucency_value(en, 0, translucency);
	set_application_car_object_translucency_value(en, 1, translucency);
}

// FUNCTION: 0x4e2ec0
void overload_ghost_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_GHOST] = update_ghost_entity_fn;
}
