/* \fr3\source\entity\people\driver\ai\behave\bh_prcv.c: what a computer driver perceives: the bends ahead, the cars around it and the
   gaps between them. Names are FR2's where it has them. */

#include <math.h>
#include <float.h>
#include <stdlib.h>
#include <string.h>
#include <ai.h>
#include <bh_prcv.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <vector.h>

#define NUMBER_OF_GAP_CARS 6
#define NUMBER_OF_GAPS 14
#define TIME_TO_MAX_BRAKING 0.01f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SIGN(x) ((x) >= 0.0f ? 1.0f : -1.0f)

typedef struct
{
	ENTITY *car;
	float x_min;
	float x_max;
	float offset;
	float width;
	float time_to_approach;
	float distance;
	int used;
	int alongside;
} CAR_GAP_DATA;

typedef struct
{
	CAR_GAP_DATA cars[NUMBER_OF_GAP_CARS];
	CAR_GAP_DATA *sorted_cars[NUMBER_OF_GAP_CARS];
	float track_width;
	float x_min;
	float x_max;
	int number_of_cars;
} GAP_DATA;

/* The track being raced on; known members only. */
typedef struct
{
	char unknown_0[0x8];
	VECTOR *tangents;
	char unknown_c[0x18];
	float *interpolants;
	float *widths;
	char unknown_2c[0x4];
	float *radii;
	float *cambers;
	char unknown_38[0x8];
	float vertex_distance;
	char unknown_44[0x4];
	float length;
	float one_over_length;
	char unknown_50[0x44];
	int number_of_vertices;
} TRACK_DATA;

/* A car's model and its body; known members only. */
typedef struct
{
	char unknown_0[0x4c];
	float width;
	char unknown_50[0x4];
	float length;
} CAR_BODY;

typedef struct
{
	char unknown_0[0x168];
	float downforce;
	char unknown_16c[0x28];
	CAR_BODY *body;
} CAR_MODEL;

#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define CAR_MODEL_DATA(en) ((CAR_MODEL *)CAR_DATA(en)->car_data)

extern TRACK_DATA *do_not_use_externd_ai_track;
extern float normalise_interpolant(float interpolant);		/* normalise_interpolant */
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_normal_on_racing_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern float get_racing_line_offset_from_interpolant(float interpolant, int vertex);
extern ENTITY *get_session_entity(void);
extern int get_entity_list_size(ENTITY *en, LIST_TYPES type);
extern ENTITY *get_entity_last_child(ENTITY *en, LIST_TYPES type);
extern float get_steering_lookahead_distance(ENTITY *car_en);

/* How fast a car can go through a bend. */

char *car_position_type_names[] =
{
	"INVALID",
	"AHEAD",
	"BEHIND"
};

// FUNCTION: 0x4e8700
float get_maximum_corner_speed(ENTITY *car_en, float radius, int vertex)
{
	float downforce;
	float maximum;
	CAR_MODEL *car_model;
	float speed;
	float grip;
	float second_speed;

	radius = (float)fabs(radius);
	grip = CAR_DATA(car_en)->max_tyre_lateral_acc;
	if (grip > 1.0f)
		maximum = grip;
	else
		maximum = 1.0f;
	speed = (float)sqrt(maximum * radius);
	car_model = CAR_MODEL_DATA(car_en);
	if (speed < 40.0f)
	{
		float factor = CLAMP((speed - 20.0f) / 20.0f, 0.0f, 1.0f);

		downforce = (car_model->downforce - 1.0f) * factor + 1.0f;
	}
	else
		downforce = car_model->downforce;
	grip *= downforce;
	grip += (float)sin(do_not_use_externd_ai_track->cambers[vertex]) * grip;
	second_speed = (float)sqrt(MAX(grip, 1.0f) * radius);
	return second_speed;
}

// FUNCTION: 0x4e8820
float get_smallest_lookahead_acceleration(ENTITY *car_en, int *target_vertex, float *target_distance, float lookahead_distance,
	float dcc_avail, float time_to_max_braking, float radius_modifier)
{
	float distance_checked;
	float test_radius;
	float time_required_to_change_speed;
	float desired_acc;
	float smallest_radius;
	float distance_required_to_change_speed;
	int test_vertex;
	float max_dcc;
	float distance_to_radius;
	float speed_change;
	float test_ipos;
	float car_interpolant;
	int current_vertex;
	float distance_to_check;
	float smallest_acc;
	float radius;
	float current_speed;
	float target_speed;

	max_dcc = CAR_DATA(car_en)->maximum_deceleration;
	current_speed = CAR_DATA(car_en)->speed;
	car_interpolant = CAR_DATA(car_en)->interpolant;
	current_vertex = CAR_DATA(car_en)->current_vertex;
	test_vertex = current_vertex;
	distance_checked = 0.0f;
	*target_vertex = current_vertex;
	smallest_acc = FLT_MAX;
	distance_checked = 0.0f;
	distance_to_check = CLAMP(lookahead_distance, 0.0f, 1000.0f);
	smallest_radius = FLT_MAX;
	distance_to_radius = FLT_MAX;
	*target_distance = FLT_MAX;
	while (distance_checked < distance_to_check)
	{
		if (test_vertex >= do_not_use_externd_ai_track->number_of_vertices)
			test_vertex -= do_not_use_externd_ai_track->number_of_vertices;
		test_radius = do_not_use_externd_ai_track->radii[test_vertex];
		test_ipos = do_not_use_externd_ai_track->interpolants[test_vertex];
		radius = (float)fabs(test_radius * radius_modifier);
		if (radius < smallest_radius)
		{
			smallest_radius = radius;
			target_speed = get_maximum_corner_speed(car_en, radius, test_vertex);
			desired_acc = target_speed - current_speed;
			if (test_ipos > car_interpolant || test_vertex == current_vertex)
				distance_to_radius = (test_ipos - car_interpolant) * do_not_use_externd_ai_track->length;
			else
				distance_to_radius = (test_ipos + 1.0f - car_interpolant) * do_not_use_externd_ai_track->length;
			distance_to_radius -= do_not_use_externd_ai_track->vertex_distance;
			if (desired_acc < 0.0f)
				calc_braking_time_and_distance(car_en, current_speed, target_speed, max_dcc, dcc_avail, time_to_max_braking,
					&time_required_to_change_speed, &distance_required_to_change_speed);
			if (desired_acc < smallest_acc)
			{
				smallest_acc = desired_acc;
				*target_vertex = test_vertex;
			}
		}
		distance_checked += do_not_use_externd_ai_track->vertex_distance;
		test_vertex++;
	}
	if (smallest_acc < 0.0f)
		*target_distance = distance_to_radius;
	return smallest_acc;
}

// FUNCTION: 0x4e89f0
void calc_braking_time_and_distance(ENTITY *en, float current_speed, float target_speed, float max_dcc, float dcc_avail,
	float time_to_max_braking, float *lookahead_time, float *lookahead_distance)
{
	float speed_change_required = target_speed - current_speed;
	float la_time_at_max_acc;

	if (speed_change_required < 0.0f)
	{
		speed_change_required = (float)fabs(speed_change_required);
		if (speed_change_required > 0.0f && max_dcc > 0.0f)
			la_time_at_max_acc = speed_change_required / max_dcc;
		else
			la_time_at_max_acc = 0.0f;
		*lookahead_time = la_time_at_max_acc;
		*lookahead_distance = (current_speed + target_speed) * *lookahead_time * 0.5f;
	}
	else
	{
		*lookahead_time = 0.0f;
		*lookahead_distance = 0.0f;
	}
}

// FUNCTION: 0x4e8a80
float bh_calc_direction_dp(ENTITY *car_en)
{
	VECTOR track_tangent;
	VECTOR *car_zv = &CAR_DATA(car_en)->viewpoint.zv;
	int car_cv = CAR_DATA(car_en)->current_vertex;

	track_tangent.x = do_not_use_externd_ai_track->tangents[car_cv].x;
	track_tangent.y = do_not_use_externd_ai_track->tangents[car_cv].y;
	track_tangent.z = do_not_use_externd_ai_track->tangents[car_cv].z;
	track_tangent.w = do_not_use_externd_ai_track->tangents[car_cv].w;
	return vector_xyz_dot_product_function(car_zv, &track_tangent);
}

// FUNCTION: 0x4e8ae0
float get_car_offset_from_centre_line(ENTITY *car_en)
{
	float rl_offset = CAR_DATA(car_en)->racing_line_offset;
	float add_offset = CAR_DATA(car_en)->offset;

	return add_offset + rl_offset;
}

// FUNCTION: 0x4e8b10
float get_shortest_track_distance_between_cars(ENTITY *en, ENTITY *en_ahead)
{
	float z_distance_between;
	float track_length = do_not_use_externd_ai_track->length;
	float ip1 = CAR_DATA(en)->total_interpolant;
	float ip2 = CAR_DATA(en_ahead)->total_interpolant;

	if (ip1 > ip2)
	{
		float ip_temp = ip1;

		ip1 = ip2;
		ip2 = ip_temp;
	}
	z_distance_between = (ip2 - ip1) * track_length;
	while (z_distance_between > track_length)
		z_distance_between -= track_length;
	while (z_distance_between < 0.0f)
		z_distance_between += track_length;
	return z_distance_between;
}

// FUNCTION: 0x4e8bb0
float get_track_distance_between_car_and_car_ahead(ENTITY *en, ENTITY *en_ahead)
{
	float ip1;
	float ip2;
	float track_length;
	float z_distance_between;

	track_length = do_not_use_externd_ai_track->length;
	ip1 = CAR_DATA(en)->total_interpolant;
	ip2 = CAR_DATA(en_ahead)->total_interpolant;
	z_distance_between = (ip2 - ip1) * track_length;
	while (z_distance_between > track_length)
		z_distance_between -= track_length;
	while (z_distance_between < 0.0f)
		z_distance_between += track_length;
	return z_distance_between;
}

// FUNCTION: 0x4e8c20
void get_car_dimensions_on_track(ENTITY *car_en, float *width, float *length)
{
	CAR_BODY *body_data;
	VECTOR normal;
	float xv_dp;
	VECTOR *car_xv;
	float car_length;
	float car_width;
	VECTOR *car_zv;
	float zv_dp;
	float interpolant;
	int current_vertex;

	body_data = CAR_MODEL_DATA(car_en)->body;
	car_width = body_data->width;
	car_length = body_data->length;
	current_vertex = CAR_DATA(car_en)->current_vertex;
	interpolant = CAR_DATA(car_en)->interpolant;
	car_xv = &CAR_DATA(car_en)->viewpoint.xv;
	car_zv = &CAR_DATA(car_en)->viewpoint.zv;
	get_normal_on_racing_line_at_param(interpolant, current_vertex, &normal);
	xv_dp = (float)fabs(vector_xyz_dot_product_function(&normal, car_xv));
	zv_dp = (float)fabs(vector_xyz_dot_product_function(&normal, car_zv));
	if (length)
		*length = (1.0f - xv_dp) * car_width + (1.0f - zv_dp) * car_length;
	if (width)
		*width = xv_dp * car_width + zv_dp * car_length;
}

// FUNCTION: 0x4e8cd0
ENTITY *get_nearest_car_to_car(ENTITY *car_en, NEAREST_CAR_SEARCH_TYPES search_type)
{
	ENTITY *session_en = get_session_entity();
	ENTITY *nearest_en = NULL;

	switch (search_type)
	{
		case NEAREST_CAR_SEARCH_TYPE_AHEAD:
			nearest_en = fn_get_entity_child_pred[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
			if (!nearest_en)
				nearest_en = get_entity_last_child(session_en, LIST_TYPE_SESSION_CAR);
			break;
		case NEAREST_CAR_SEARCH_TYPE_BEHIND:
			nearest_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
			if (!nearest_en)
				nearest_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
			break;
		default:
#line 690 "\fr3\source\entity\people\driver\ai\behave\bh_prcv.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("get_nearest_car_to_car: Invalid search type: %d", search_type);
			break;
	}
	return nearest_en;
}

/* How much faster along the track a car goes than another. */
// FUNCTION: 0x4e8db0
float get_obstacle_approach_speed(ENTITY *car_en, ENTITY *obstacle)
{
	float obstacle_speed;
	VECTOR *car_zv;
	float car_speed;
	float speed_sign;
	int current_vertex;
	VECTOR track_tangent;
	float dp;

	car_zv = &CAR_DATA(car_en)->viewpoint.zv;
	car_speed = CAR_DATA(car_en)->speed;
	current_vertex = CAR_DATA(car_en)->current_vertex;
	track_tangent.x = do_not_use_externd_ai_track->tangents[current_vertex].x;
	track_tangent.y = do_not_use_externd_ai_track->tangents[current_vertex].y;
	track_tangent.z = do_not_use_externd_ai_track->tangents[current_vertex].z;
	track_tangent.w = do_not_use_externd_ai_track->tangents[current_vertex].w;
	dp = vector_xyz_dot_product_function(car_zv, &track_tangent);
	speed_sign = SIGN(dp);
	car_speed *= speed_sign;
	car_zv = &CAR_DATA(obstacle)->viewpoint.zv;
	obstacle_speed = CAR_DATA(obstacle)->speed;
	current_vertex = CAR_DATA(obstacle)->current_vertex;
	track_tangent.x = do_not_use_externd_ai_track->tangents[current_vertex].x;
	track_tangent.y = do_not_use_externd_ai_track->tangents[current_vertex].y;
	track_tangent.z = do_not_use_externd_ai_track->tangents[current_vertex].z;
	track_tangent.w = do_not_use_externd_ai_track->tangents[current_vertex].w;
	dp = vector_xyz_dot_product_function(car_zv, &track_tangent);
	speed_sign = SIGN(dp);
	obstacle_speed *= speed_sign;
	return car_speed - obstacle_speed;
}

// FUNCTION: 0x4e8ec0
int find_nearest_approach(ENTITY *car_en, ENTITY *obstacle, AI_PERCEPTION *car_perceptions, float *time_until_nearest_approach,
	float *relative_speed)
{
	float combined_half_length;
	float ip2 = CAR_DATA(obstacle)->interpolant;
	float ip1 = CAR_DATA(car_en)->interpolant;
	int return_value = 0;
	float distance_between;
	CAR_BODY *obstacle_body_data;
	float ip_diff;
	CAR_BODY *car_body_data;

	car_body_data = CAR_MODEL_DATA(car_en)->body;
	obstacle_body_data = CAR_MODEL_DATA(obstacle)->body;
	ip_diff = ip1 > ip2 ? ip2 + 1.0f : ip2;
	ip_diff -= ip1;
	combined_half_length = (CAR_MODEL_DATA(car_en)->body->length + CAR_MODEL_DATA(obstacle)->body->length) * 0.5f;
	distance_between = ip_diff * do_not_use_externd_ai_track->length - combined_half_length;
	*relative_speed = get_obstacle_approach_speed(car_en, obstacle);
	if (*relative_speed > 0.0f)
	{
		*time_until_nearest_approach = distance_between / *relative_speed;
		return 1;
	}
	else
	{
		*time_until_nearest_approach = FLT_MAX;
		return 0;
	}
}

// FUNCTION: 0x4e8f80
void calculate_normal_acceleration_data(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	float target_distance;
	float car_speed;
	float dcc_avail;
	int target_vertex;

	dcc_avail = CAR_DATA(car_en)->maximum_deceleration;
	car_speed = CAR_DATA(car_en)->speed;
	calc_braking_time_and_distance(car_en, car_speed, 0.0f, dcc_avail, dcc_avail, TIME_TO_MAX_BRAKING,
		&perceptions->current_braking_time, &perceptions->current_braking_distance);
	perceptions->required_acc = get_smallest_lookahead_acceleration(car_en, &target_vertex, &target_distance,
		perceptions->current_braking_distance, dcc_avail, TIME_TO_MAX_BRAKING, 1.0f);
	perceptions->target_racing_speed = perceptions->required_acc + car_speed;
}

/* Lists the cars ahead; the ones that don't count are marked as used. */
// FUNCTION: 0x4e8ff0
void initialise_gap_data(GAP_DATA *gap_data, ENTITY *car_en)
{
	ENTITY *target_car_en;
	int loop;
	int total_car_count;
	int car_current_vertex;
	int car_loop_index;
	ENTITY *session_en;

	session_en = get_session_entity();
	car_current_vertex = CAR_DATA(car_en)->current_vertex;
	gap_data->track_width = do_not_use_externd_ai_track->widths[car_current_vertex];
	gap_data->x_max = gap_data->track_width * 0.5f;
	gap_data->x_min = -gap_data->track_width * 0.5f;
	gap_data->number_of_cars = NUMBER_OF_GAP_CARS;
	for (loop = 0; loop < gap_data->number_of_cars; loop++)
		gap_data->sorted_cars[loop] = &gap_data->cars[loop];
	memset(gap_data->cars, 0, gap_data->number_of_cars * sizeof(CAR_GAP_DATA));
	total_car_count = get_entity_list_size(session_en, LIST_TYPE_SESSION_CAR);
	if (total_car_count < gap_data->number_of_cars)
	{
		for (loop = total_car_count; loop < gap_data->number_of_cars; loop++)
			gap_data->cars[loop].used = 1;
		gap_data->number_of_cars = total_car_count;
	}
	target_car_en = fn_get_entity_child_pred[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	for (car_loop_index = 0; car_loop_index < total_car_count; car_loop_index++)
	{
		CAR_GAP_DATA *car_gap_data = &gap_data->cars[car_loop_index];
		int control_type;

		if (!target_car_en)
			target_car_en = get_entity_last_child(get_session_entity(), LIST_TYPE_SESSION_CAR);
		control_type = CAR_DATA(target_car_en)->control_type;
		if (control_type != 2 && control_type != 6)
		{
			if (target_car_en != car_en)
				car_gap_data->car = target_car_en;
			else
			{
				car_gap_data->used = 1;
				gap_data->number_of_cars--;
			}
		}
		else
		{
			car_gap_data->used = 1;
			gap_data->number_of_cars--;
		}
		target_car_en = fn_get_entity_child_pred[target_car_en->type][LIST_TYPE_SESSION_CAR](target_car_en, LIST_TYPE_SESSION_CAR);
	}
}

// FUNCTION: 0x4e9180
void calculate_preliminary_obstacles(GAP_DATA *gap_data, ENTITY *car_en)
{
	float clearance;
	SESSION_ENTITY *session;
	ENTITY *session_en;
	int car_loop_index;
	int alongside_flag;
	int number_of_cars = 0;
	float distance_behind;
	float target_car_offset;
	float car_offset;
	float half_track_width;
	CAR_BODY *car_body_data;
	ENTITY *target_car;
	float distance_to_offset;
	float width;
	float *settings;

	session_en = get_session_entity();
	car_body_data = CAR_MODEL_DATA(car_en)->body;
	session = session_en->data;
	settings = session->difficulty[session->difficulty_level];
	clearance = settings[12];
	alongside_flag = 0;
	number_of_cars = NUMBER_OF_GAP_CARS;
	car_offset = get_car_offset_from_centre_line(car_en);
	for (car_loop_index = 0; car_loop_index < number_of_cars; car_loop_index++)
	{
		CAR_GAP_DATA *car_gap_data = &gap_data->cars[car_loop_index];

		if (!car_gap_data->used)
		{
			float distance_between_cars;
			int target_car_current_vertex;
			CAR_BODY *target_car_body_data;
			float combined_half_length;

			target_car = car_gap_data->car;
			target_car_current_vertex = CAR_DATA(target_car)->current_vertex;
			target_car_body_data = CAR_MODEL_DATA(target_car)->body;
			combined_half_length = (car_body_data->length + target_car_body_data->length) * 0.5f;
			distance_between_cars = get_track_distance_between_car_and_car_ahead(car_en, target_car);
			distance_behind = do_not_use_externd_ai_track->length - distance_between_cars;
			if (distance_behind <= combined_half_length)
				distance_between_cars = distance_behind;
			if (distance_between_cars < 500.0f)
			{
				car_gap_data->distance = distance_between_cars - combined_half_length;
				target_car_offset = get_car_offset_from_centre_line(target_car);
				get_car_dimensions_on_track(target_car, &width, NULL);
				car_gap_data->width = width;
				car_gap_data->offset = target_car_offset;
				distance_to_offset = width * 0.5f;
				distance_to_offset += clearance;
				car_gap_data->x_min = target_car_offset - distance_to_offset;
				car_gap_data->x_max = target_car_offset + distance_to_offset;
				half_track_width = do_not_use_externd_ai_track->widths[target_car_current_vertex] * 0.5f;
				if (car_gap_data->x_min >= 0.0f)
				{
					if (car_gap_data->x_min > half_track_width)
					{
						gap_data->number_of_cars--;
						car_gap_data->used = 1;
					}
				}
				else if (car_gap_data->x_max < 0.0f && -half_track_width > car_gap_data->x_max)
				{
					gap_data->number_of_cars--;
					car_gap_data->used = 1;
				}
				if (!car_gap_data->used && (float)fabs(distance_between_cars) < combined_half_length)
				{
					alongside_flag = 1;
					car_gap_data->alongside = 1;
					if (car_offset > target_car_offset)
					{
						if (car_gap_data->x_max > gap_data->x_min)
							gap_data->x_min = car_gap_data->x_max;
					}
					else
					{
						if (car_gap_data->x_min < gap_data->x_max)
							gap_data->x_max = car_gap_data->x_min;
					}
				}
			}
			else
			{
				gap_data->number_of_cars--;
				car_gap_data->used = 1;
			}
		}
	}
	if (alongside_flag)
	{
		for (car_loop_index = 0; car_loop_index < number_of_cars; car_loop_index++)
		{
			CAR_GAP_DATA *car_gap_data = &gap_data->cars[car_loop_index];

			if (!car_gap_data->used && (car_gap_data->x_min > gap_data->x_max || car_gap_data->x_max < gap_data->x_min))
			{
				gap_data->number_of_cars--;
				car_gap_data->used = 1;
			}
		}
	}
}

// FUNCTION: 0x4e9400
void calculate_approach_times_and_nearest_obstacle(GAP_DATA *gap_data, ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	float target_relative_speed;
	int nearest_index;
	float shortest_distance;
	int car_loop_index;
	int intercept_flag;
	float shortest_time_to_approach;

	nearest_index = -1;
	shortest_distance = FLT_MAX;
	shortest_time_to_approach = FLT_MAX;
	target_relative_speed = 0.0f;
	intercept_flag = 0;
	for (car_loop_index = 0; car_loop_index < NUMBER_OF_GAP_CARS; car_loop_index++)
	{
		CAR_GAP_DATA *car_gap_data = &gap_data->cars[car_loop_index];

		if (!car_gap_data->used)
		{
			float relative_speed;
			float time_to_approach;
			ENTITY *target_car;
			float x_min;

			target_car = car_gap_data->car;
			time_to_approach = 0.0f;
			if (!car_gap_data->alongside)
			{
				intercept_flag = find_nearest_approach(car_en, target_car, perceptions, &time_to_approach, &relative_speed);
				if (time_to_approach < 0.0f)
					time_to_approach = 0.0f;
			}
			if ((float)fabs(car_gap_data->distance) < 6.0f || (intercept_flag && time_to_approach < 20.0f))
			{
				float half_track_width;
				int obstacle_vertex;

				obstacle_vertex = CAR_DATA(car_gap_data->car)->current_vertex;
				half_track_width = do_not_use_externd_ai_track->widths[obstacle_vertex] * 0.5f;
				if (half_track_width < gap_data->x_max)
					gap_data->x_max = half_track_width;
				if (-half_track_width > gap_data->x_min)
					gap_data->x_min = -half_track_width;
				if (car_gap_data->x_max > gap_data->x_max && car_gap_data->x_min < gap_data->x_max)
					gap_data->x_max = car_gap_data->x_min;
				if (!car_gap_data->used && car_gap_data->x_min < gap_data->x_min && car_gap_data->x_max > gap_data->x_min)
					gap_data->x_min = car_gap_data->x_max;
				if (!car_gap_data->used)
				{
					car_gap_data->time_to_approach = time_to_approach;
					if (time_to_approach < shortest_time_to_approach)
					{
						if (car_gap_data->distance < shortest_distance)
							shortest_distance = car_gap_data->distance;
						shortest_time_to_approach = time_to_approach;
						target_relative_speed = relative_speed;
						nearest_index = car_loop_index;
					}
				}
			}
			else
			{
				gap_data->number_of_cars--;
				car_gap_data->used = 1;
			}
		}
	}
	perceptions->relative_speed = target_relative_speed;
	if (nearest_index > -1 && shortest_time_to_approach < FLT_MAX)
	{
		perceptions->obstacle = gap_data->cars[nearest_index].car;
		perceptions->distance_between_cars = shortest_distance;
		perceptions->time_until_obstacle_approach = shortest_time_to_approach;
		perceptions->relative_speed = target_relative_speed;
		if (gap_data->cars[nearest_index].alongside)
			perceptions->obstacle_alongside = 1;
	}
	else
	{
		perceptions->obstacle = NULL;
		perceptions->time_until_obstacle_approach = 0.0f;
		perceptions->distance_between_cars = 0.0f;
	}
}

/* Where the other cars will be by the time this one gets there. */
// FUNCTION: 0x4e9620
void get_car_predictive_offsets(GAP_DATA *gap_data, ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	float clearance;
	ENTITY *session_en;
	int car_loop_index;

	session_en = get_session_entity();
	clearance = ((SESSION_ENTITY *)session_en->data)->difficulty[((SESSION_ENTITY *)session_en->data)->difficulty_level][12];
	for (car_loop_index = 0; car_loop_index < NUMBER_OF_GAP_CARS; car_loop_index++)
	{
		CAR_GAP_DATA *car_gap_data = &gap_data->cars[car_loop_index];

		if (!car_gap_data->used)
		{
			int control_type = CAR_DATA(car_en)->control_type;

			if (control_type != 5)
			{
				float time = CLAMP(car_gap_data->time_to_approach, 0.0f, 10.0f);
				float lookahead_distance = CAR_DATA(car_en)->speed * time;
				float lookahead_interpolant = CAR_DATA(car_gap_data->car)->interpolant;
				float rl_offset_at_lookahead;
				float distance_to_offset;
				float target_car_offset;
				float add_offset_at_lookahead;

				if (lookahead_distance > 0.0f && lookahead_distance < 1000.0f)
				{
					lookahead_interpolant += lookahead_distance * do_not_use_externd_ai_track->one_over_length * 0.5f;
					lookahead_interpolant = normalise_interpolant(lookahead_interpolant);
				}
				rl_offset_at_lookahead = get_racing_line_offset_from_interpolant(lookahead_interpolant, calc_current_vertex(lookahead_interpolant,
					CAR_DATA(car_gap_data->car)->current_vertex));
				if (CAR_DATA(car_gap_data->car)->behaviour_type != 8)
					add_offset_at_lookahead = CAR_DATA(car_gap_data->car)->offset;
				else
					add_offset_at_lookahead = 0.0f;
				distance_to_offset = car_gap_data->width * 0.5f;
				target_car_offset = rl_offset_at_lookahead + add_offset_at_lookahead;
				distance_to_offset += clearance;
				car_gap_data->x_min = target_car_offset - distance_to_offset;
				car_gap_data->x_max = target_car_offset + distance_to_offset;
			}
		}

	}
}

// FUNCTION: 0x4e9770
int compare_x_min_value_for_qsort(const void *e1, const void *e2)
{
	CAR_GAP_DATA *car_gap_data_1;
	CAR_GAP_DATA *car_gap_data_2;
	float x_min_2;
	float x_min_1;

	car_gap_data_1 = *(CAR_GAP_DATA **)e1;
	car_gap_data_2 = *(CAR_GAP_DATA **)e2;
	if (car_gap_data_1->used)
		x_min_1 = 10000.0f;
	else
		x_min_1 = car_gap_data_1->x_min;
	if (car_gap_data_2->used)
		x_min_2 = 10000.0f;
	else
		x_min_2 = car_gap_data_2->x_min;

	return (int)((x_min_1 - x_min_2) * 100.0f);
}

// FUNCTION: 0x4e97d0
void sort_gap_cars_by_x_min(GAP_DATA *gap_data)
{
	qsort(gap_data->sorted_cars, NUMBER_OF_GAP_CARS, sizeof(CAR_GAP_DATA *), compare_x_min_value_for_qsort);
}

// FUNCTION: 0x4e97f0
void calculate_gap_values(GAP_DATA *gap_data, float *gaps, int *num_gap_vertices, int *num_gaps)
{
	int car_has_been_used;
	CAR_GAP_DATA *current_car_gap_data;
	int initial_car_count;
	int loop_index;
	int gap_is_open;
	int just_started;

	*num_gap_vertices = 0;
	gap_is_open = 0;
	just_started = 1;
	car_has_been_used = 0;
	initial_car_count = gap_data->number_of_cars;
	if (gap_data->x_min < gap_data->x_max)
	{
		if (initial_car_count > 0)
		{
			for (loop_index = 0; loop_index < initial_car_count; loop_index++)
			{
				current_car_gap_data = gap_data->sorted_cars[loop_index];
				if (!gap_is_open)
				{
					if (just_started)
					{
						gaps[*num_gap_vertices] = gap_data->x_min;
						gap_is_open = 1;
						(*num_gap_vertices)++;
						if (current_car_gap_data->x_min <= gap_data->x_min)
							car_has_been_used = 1;
						else
							car_has_been_used = 0;
						just_started = 0;
					}
					else if (current_car_gap_data->x_max > gaps[*num_gap_vertices - 1] && current_car_gap_data->x_max < gap_data->x_max)
					{
						if (loop_index == gap_data->number_of_cars - 1)
						{
							gaps[*num_gap_vertices] = current_car_gap_data->x_max;
							gap_is_open = 1;
							(*num_gap_vertices)++;
							car_has_been_used = 1;
						}
						else if (gap_data->sorted_cars[loop_index + 1]->x_min > current_car_gap_data->x_max)
						{
							gaps[*num_gap_vertices] = current_car_gap_data->x_max;
							gap_is_open = 1;
							(*num_gap_vertices)++;
							car_has_been_used = 1;
						}
					}
				}
				if (gap_is_open && !car_has_been_used)
				{
					if (current_car_gap_data->x_min > gaps[*num_gap_vertices - 1])
					{
						gaps[*num_gap_vertices] = current_car_gap_data->x_min;
						gap_is_open = 0;
						loop_index--;
						(*num_gap_vertices)++;
						car_has_been_used = 0;
					}
					else
					{
						gaps[*num_gap_vertices] = gap_data->x_max;
						gap_is_open = 0;
						(*num_gap_vertices)++;
						car_has_been_used = 0;
					}
				}
				else
					car_has_been_used = 0;
			}
			if (gap_is_open)
			{
				gaps[*num_gap_vertices] = gap_data->x_max;
				(*num_gap_vertices)++;
			}
			*num_gaps = *num_gap_vertices / 2;
		}
		else
		{
			gaps[0] = gap_data->x_min;
			gaps[1] = gap_data->x_max;
			*num_gap_vertices = 2;
			*num_gaps = 1;
		}
	}
	else
	{
		gaps[0] = -0.01f;
		gaps[1] = 0.01f;
		*num_gap_vertices = 2;
		*num_gaps = 1;
	}
}

// FUNCTION: 0x4e9a00
void calculate_gaps_ahead(ENTITY *car_en, AI_PERCEPTION *perceptions, float *gaps, int unused, int *num_gaps, int *num_gap_vertices)
{
	GAP_DATA gap_data;

	initialise_gap_data(&gap_data, car_en);
	calculate_preliminary_obstacles(&gap_data, car_en);
	calculate_approach_times_and_nearest_obstacle(&gap_data, car_en, perceptions);
	get_car_predictive_offsets(&gap_data, car_en, perceptions);
	sort_gap_cars_by_x_min(&gap_data);
	calculate_gap_values(&gap_data, gaps, num_gap_vertices, num_gaps);
}

/* source uncertain (docs/uncertain-matches.md): gap_available cleared twice, the equal branches for the current gap */
// FUNCTION: 0x4e9a80
int get_obstacle_and_best_gap_ahead(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	ENTITY *session_en = get_session_entity();
	ENTITY *driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	int gap_index;
	float car_width;
	float track_offset;
	float la_ip;
	float la_distance;
	float gaps[NUMBER_OF_GAPS];
	int car_current_gap;
	float distance_to_gap_centre;
	float gap_centre;
	float car_offset;
	float gap_width;
	float car_interpolant;
	float gap1;
	float gap2;
	float width;
	int return_value;
	float shortest_distance;
	int num_gaps;
	int current_vertex;
	int target_gap_index;
	int i;
	int num_gap_vertices;
	int la_vertex;
	int gap_available;

	for (i = 0; i < NUMBER_OF_GAPS; i++)
		gaps[i] = 0.0f;
	num_gaps = NUMBER_OF_GAPS;
	perceptions->obstacle = NULL;
	car_interpolant = CAR_DATA(car_en)->interpolant;
	current_vertex = CAR_DATA(car_en)->current_vertex;
	car_current_gap = ((DRIVER_ENTITY *)driver_en->data)->chosen_gap;
	gap_index = 0;
	gap_available = 0;
	calculate_gaps_ahead(car_en, perceptions, gaps, 0, &num_gaps, &num_gap_vertices);
	car_offset = get_car_offset_from_centre_line(car_en);
	shortest_distance = FLT_MAX;
	target_gap_index = -1;
	get_car_dimensions_on_track(car_en, &car_width, NULL);
	width = car_width;
	gap_available = 0;
	for (i = 0; i < num_gaps; i++, gap_index += 2)
	{
		gap_width = gaps[i * 2 + 1] - gaps[i * 2];
		gap_centre = gaps[i * 2] + gap_width * 0.5f;
		gap_width = (float)fabs(gap_width);
		distance_to_gap_centre = (float)fabs(gap_centre - car_offset);
		if (distance_to_gap_centre > width)
			distance_to_gap_centre -= gap_width - width;
		if (gap_width >= width && distance_to_gap_centre < shortest_distance)
		{
			if (perceptions->obstacle)
			{
				int obstacle_current_vertex = CAR_DATA(perceptions->obstacle)->current_vertex;
				float distance = (float)fabs(CAR_DATA(car_en)->speed) * perceptions->time_until_obstacle_approach;

				la_distance = MAX(distance, 0.0f);
				la_ip = CAR_DATA(perceptions->obstacle)->interpolant + la_distance / do_not_use_externd_ai_track->length;
				la_ip = normalise_interpolant(la_ip);
				la_vertex = calc_current_vertex(la_ip, obstacle_current_vertex);
			}
			else
			{
				la_distance = get_steering_lookahead_distance(car_en);
				la_ip = car_interpolant + la_distance * do_not_use_externd_ai_track->one_over_length;
				la_ip = normalise_interpolant(la_ip);
				la_vertex = calc_current_vertex(la_ip, current_vertex);
			}
			track_offset = get_racing_line_offset_from_interpolant(la_ip, la_vertex);
			if (la_distance < 1000.0f)
			{
				if (gap_index == car_current_gap)
				{
					target_gap_index = gap_index;
					shortest_distance = distance_to_gap_centre;
				}
				else
				{
					target_gap_index = gap_index;
					shortest_distance = distance_to_gap_centre;
				}
				if ((float)fabs(gaps[target_gap_index + 1]) < (float)fabs(gaps[target_gap_index]))
				{
					gap1 = gaps[target_gap_index + 1];
					gap2 = gaps[target_gap_index];
				}
				else
				{
					gap1 = gaps[target_gap_index];
					gap2 = gaps[target_gap_index + 1];
				}
				((DRIVER_ENTITY *)driver_en->data)->chosen_gap = target_gap_index;
				perceptions->gap_target_offset_from_centre_line = gap_centre;
				if (gap_width > width)
					perceptions->gap_target_offset_from_centre_line = SIGN(gap2 - gap1) * car_width * 0.5f + gap1;
			}
			else
				gap_available = 1;
		}
	}
	if (target_gap_index > -1)
	{
		gap_available = 1;
		perceptions->chosen_gap[0] = gaps[target_gap_index];
		perceptions->chosen_gap[1] = gaps[target_gap_index + 1];
		perceptions->distance_to_travel_laterally = shortest_distance;
	}
	return_value = 1;
	if (target_gap_index == -1)
	{
		perceptions->chosen_gap[0] = gaps[0];
		perceptions->chosen_gap[1] = gaps[1];
		perceptions->distance_to_travel_laterally = 0.0f;
		((DRIVER_ENTITY *)driver_en->data)->chosen_gap = -1;
	}
	perceptions->gap_available = gap_available;
	return return_value;
}

// FUNCTION: 0x4e9de0
int get_car_inside_chosen_gap(ENTITY *car_en, AI_PERCEPTION *perceptions)
{
	VECTOR normal;
	int return_value = 0;
	float lateral_speed;
	float car_min;
	float car_max;
	float half_car_width;
	float car_offset;
	int current_vertex = CAR_DATA(car_en)->current_vertex;
	float interpolant = CAR_DATA(car_en)->interpolant;

	get_normal_on_racing_line_at_param(interpolant, current_vertex, &normal);
	lateral_speed = vector_xyz_dot_product_function(&CAR_DATA(car_en)->velocity, &normal);
	if (perceptions->obstacle)
		lateral_speed = vector_xyz_dot_product_function(&CAR_DATA(perceptions->obstacle)->velocity, &normal);
	car_offset = get_car_offset_from_centre_line(car_en);
	half_car_width = CAR_MODEL_DATA(car_en)->body->width * 0.5f;
	car_min = car_offset - half_car_width;
	car_max = car_offset + half_car_width;
	if (car_min >= perceptions->chosen_gap[0] && car_max <= perceptions->chosen_gap[1])
		return_value = 1;
	return return_value;
}
