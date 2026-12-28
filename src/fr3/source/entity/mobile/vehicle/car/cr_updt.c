/* \fr3\source\entity\mobile\vehicle\car\cr_updt.c: updates a car each frame, moves the cars of other machines and passes the
   computer drivers' decisions to the car's model. update_car_offsets is FR2's name, the others are ours. */

#include <math.h>
#include <string.h>
#include <ai.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <matrix.h>
#include <partemit.h>
#include <vector.h>
#include <wheeleff.h>
#include "../../../../database/db_car.h"

#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RANDOM_NUMBER() (game_seed = game_seed * 1103515245 + 12345, (game_seed >> 16) & 0x7fff)
#define RANDOM_FLOAT() ((float)RANDOM_NUMBER() / 32767.0f)
#define CAR_STATE_PTR(id) ((id) > -1 ? &car_states[id] : NULL)
#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define CAR_CONTROL_DATA(en) ((CAR_MODEL_CONTROL *)CAR_DATA(en)->car_model)

#define NETWORK_CONTROL_DATA(raw) ((NETWORK_CONTROL *)(raw)->network_control)

enum CAR_CONTROL_TYPES
{
	CAR_CONTROL_TYPE_1 = 1,
	CAR_CONTROL_TYPE_2,
	CAR_CONTROL_TYPE_NETWORK,
	CAR_CONTROL_TYPE_4,
	CAR_CONTROL_TYPE_PLAYER,
	CAR_CONTROL_TYPE_6
};

/* A 3D object in the world; known members only. */
typedef struct
{
	int data_0;
	int scene_id;
	int data_8[2];
	VIEWPOINT vp;
	char data_50[0x20];
	unsigned int visible : 1;
	unsigned int data_70_1 : 31;
} INSTANCE_3D;

/* known members only */
typedef struct
{
	char data_0[0x580];
	VECTOR position;
} CAR_MODEL_BODY;

typedef struct
{
	char data_0[0x50];
	VECTOR position;
	char data_60[0xac];
} CAR_WHEEL;

typedef struct
{
	signed char state_index;
	char data_1;
	unsigned char engine_running;
	char data_3[0x29];
	CAR_MODEL_BODY *body;
	char data_30[0x6c];
	CAR_WHEEL *wheels;
} CAR_MODEL;

/* what CAR_ENTITY.data_c0 points to; known members only */
typedef struct
{
	CAR_MODEL *model;
	char data_4[0x24];
	float desired_accelerator;
	float desired_brake;
	float brake;
	float accelerator;
	char data_38[0xc];
	float steering;
} CAR_MODEL_CONTROL;

typedef struct
{
	char data_0[0x208];
	int current_vertex;
	char data_20c[0x18];
	float total_interpolant;
	float interpolant;
	char data_22c[0xe0];
	char flags[7];
	char previous_flags[7];
	char data_31a[0x2];
} CAR_STATE;

/* The controls of a car driven on another machine: the last two received, and when. */
typedef struct
{
	float time;
	float previous_time;
	float latest[3];						/* throttle, steering, brake */
	float previous[3];
} NETWORK_CONTROL;

extern CAR_STATE car_states[];
extern float rigid_body_delta_time;					/* the physics time step */
extern int game_seed;						/* the seed of a second random number generator, see random.h */

extern void slerp_quaternion(VECTOR *result, VECTOR *from, VECTOR *to, float t);
extern void convert_quaternion_to_matrix(VIEWPOINT *result, VECTOR *q);
extern void update_car_boost(ENTITY *car_en);
extern void update_car_engine_effects(ENTITY *car_en);
extern void reset_car_effects(ENTITY *car_en);
extern void compare_and_set_current_ghost_record_with_best_ghost_record(ENTITY *car_en);
extern void update_mobile_interpolant_and_vertex(ENTITY *en);
extern void check_next_trigger(ENTITY *car_en, int force);
extern int get_car_passed_interpolant(ENTITY *en, float interpolant);
extern float get_racing_line_offset_from_interpolant(float interpolant, int vertex);
extern float get_offset_from_racing_line(float interpolant, int vertex, VECTOR *position);
extern float get_model_max_steering_angle(struct DATABASE_CONTROL_STRUCT *control, float speed);
extern void stop_car_model(CAR_MODEL_CONTROL *model);
extern void set_rigid_body_active(void *cube, int a);
extern float get_network_race_time(void);
extern void *assign_object_fader(ENTITY *en, int type, float fader_duration, float fader_cycles, float fader_min, float fader_max,
	void (*function)(ENTITY *en), void *user_variable);
extern void set_application_car_object_translucency_value(ENTITY *en, int player_index, float translucency);
extern void particle_emitter_enable(PARTICLE_EMITTER_TYPE *type);
extern void particle_emitter_set_position(PARTICLE_EMITTER_TYPE *type, VECTOR *position);
extern void particle_emitter_set_velocity(PARTICLE_EMITTER_TYPE *type, VECTOR *velocity);
extern void particle_emitter_set_size(PARTICLE_EMITTER_TYPE *type, unsigned int slot, float start_size, float end_size);
extern void particle_emitter_set_colour(PARTICLE_EMITTER_TYPE *type, unsigned int slot, RGB_COLOUR start_colour, RGB_COLOUR end_colour,
	int set_alpha);
extern void update_ai_car_model(ENTITY *car_en);		/* cr_ai.c */
extern void reset_particle_emitter_type(PARTICLE_EMITTER_TYPE *type);

void update_car_offsets(ENTITY *car_en);
void update_car_boost_strength(ENTITY *car_en);
void update_car_boost_flames(ENTITY *car_en);
void update_network_car_steering(ENTITY *car_en);
void update_network_car_brake(ENTITY *car_en);
void update_network_car_accelerator(ENTITY *car_en);
void disable_network_car(ENTITY *car_en);
void enable_network_car(ENTITY *car_en);
void network_car_fade_in_finished(ENTITY *car_en);

// FUNCTION: 0x4dfef0
void update_car_entity_fn(ENTITY *en)
{
	CAR_MODEL_CONTROL *control;
	CAR_STATE *state;
	CAR_ENTITY *raw = en->data;
	VECTOR *correction;
	int control_type;
	float time;
	INSTANCE_3D *instance;

	fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR);
	CAR_DATA(en)->mounting_translucency[0] = 1.0f;
	CAR_DATA(en)->mounting_translucency[1] = 1.0f;
	control = CAR_CONTROL_DATA(en);
	state = CAR_STATE_PTR(control->model->state_index);
	memcpy(state->previous_flags, state->flags, sizeof(state->flags));
	state->total_interpolant = CAR_DATA(en)->total_interpolant;
	state->interpolant = CAR_DATA(en)->interpolant;
	state->current_vertex = CAR_DATA(en)->current_vertex;
	instance = CAR_DATA(en)->instance;
	if (!instance->visible)
	{
		reset_car_effects(en);
		return;
	}
	if (CAR_DATA(en)->finished_flag != 1 && get_gameflow_race_state() == 3)
		raw->race_time += rigid_body_delta_time;
	if (raw->update_function)
		raw->update_function(en);
	update_car_boost_strength(en);
	control_type = CAR_DATA(en)->control_type;
	switch (control_type)
	{
		case CAR_CONTROL_TYPE_1:
		case CAR_CONTROL_TYPE_2:
			update_ai_car_model(en);
			update_car_boost(en);
			break;
		case CAR_CONTROL_TYPE_NETWORK:
		{
			VECTOR position;
			VECTOR movement;
			float new_w;
			float new_z;
			float new_y;
			float new_x;
			VECTOR rotation;
			VIEWPOINT viewpoint;

			copy_matrix(&viewpoint, &raw->viewpoint);
			position.x = viewpoint.position.x;
			position.y = viewpoint.position.y;
			position.z = viewpoint.position.z;
			position.w = viewpoint.position.w;
			if (raw->network_time_length > 0.0f)
				time = rigid_body_delta_time / raw->network_time_length;
			else
				time = 0.0f;
			raw->network_time += time;
			raw->network_time = MIN(raw->network_time, 1.0f);
			slerp_quaternion(&rotation, &raw->network_start_rotation, &raw->network_rotation, raw->network_time);
			convert_quaternion_to_matrix(&viewpoint, &rotation);
			copy_matrix(&instance->vp, &viewpoint);
			raw->network_silence_time += rigid_body_delta_time;
			if (raw->network_silence_time >= 2.0f)
			{
				if (control->model->engine_running)
					disable_network_car(en);
			}
			else
			{
				if (!control->model->engine_running && get_gameflow_race_state() == 3)
					enable_network_car(en);
				correction = &raw->network_position_correction;
				if (vector_xyz_sqr_magnitude(correction) < 0.01f)
				{
					instance->vp.position.x = raw->viewpoint.position.x;
					instance->vp.position.y = raw->viewpoint.position.y;
					instance->vp.position.z = raw->viewpoint.position.z;
					instance->vp.position.w = raw->viewpoint.position.w;
				}
				else
				{
					movement.x = raw->network_position_error.x * -(rigid_body_delta_time * 2.0f);
					movement.y = raw->network_position_error.y * -(rigid_body_delta_time * 2.0f);
					movement.z = raw->network_position_error.z * -(rigid_body_delta_time * 2.0f);
					movement.w = raw->network_position_error.w * -(rigid_body_delta_time * 2.0f);
					raw->network_position_correction.x += movement.x;
					raw->network_position_correction.y += movement.y;
					raw->network_position_correction.z += movement.z;
					raw->network_position_correction.w += movement.w;
					if (vector_xyz_sqr_magnitude(&movement) < vector_xyz_sqr_magnitude(correction))
					{
						new_x = position.x + raw->network_position_correction.x;
						new_y = position.y + raw->network_position_correction.y;
						new_z = position.z + raw->network_position_correction.z;
						new_w = position.w + raw->network_position_correction.w;
					}
					else
					{
						new_x = position.x;
						new_y = position.y;
						new_z = position.z;
						new_w = position.w;
					}
					instance->vp.position.x = new_x;
					instance->vp.position.y = new_y;
					instance->vp.position.z = new_z;
					instance->vp.position.w = new_w;
				}
			}
			update_network_car_steering(en);
			update_network_car_brake(en);
			update_network_car_accelerator(en);
			break;
		}
		case CAR_CONTROL_TYPE_4:
		case CAR_CONTROL_TYPE_PLAYER:
		case CAR_CONTROL_TYPE_6:
			break;
		default:
#line 412 "\fr3\source\entity\mobile\vehicle\car\cr_updt.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Illegal car_control_type: %d", control_type);
			break;
	}
	update_mobile_interpolant_and_vertex(en);
	if (CAR_DATA(en)->finished_flag == -1 && CAR_DATA(en)->total_interpolant > 0.0f)
		CAR_DATA(en)->finished_flag = 0;
	update_car_offsets(en);
	if (CAR_DATA(en)->finished_flag == 0 && get_gameflow_race_state() == 3)
	{
		raw->lap_time += rigid_body_delta_time;
		check_next_trigger(en, 0);
		if (fn_get_entity_first_child[en->type][LIST_TYPE_GHOST](en, LIST_TYPE_GHOST) && get_car_passed_interpolant(en, 0.0f))
			compare_and_set_current_ghost_record_with_best_ghost_record(en);
	}
	update_car_wheel_effects(en);
	update_car_engine_effects(en);
}

// FUNCTION: 0x4e03e0
void overload_car_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_CAR] = update_car_entity_fn;
}

// FUNCTION: 0x4e03f0
void update_car_offsets(ENTITY *car_en)
{
	float offset;
	float rl_offset;
	float interpolant = CAR_DATA(car_en)->interpolant;
	int current_vertex = CAR_DATA(car_en)->current_vertex;
	VECTOR *car_pos = &CAR_DATA(car_en)->viewpoint.position;

	rl_offset = get_racing_line_offset_from_interpolant(interpolant, current_vertex);
	offset = get_offset_from_racing_line(interpolant, current_vertex, car_pos);
	CAR_DATA(car_en)->racing_line_offset = rl_offset;
	CAR_DATA(car_en)->previous_offset = CAR_DATA(car_en)->offset;
	CAR_DATA(car_en)->offset = offset;
}

// FUNCTION: 0x4e0460
void update_driver_inputs_to_car(ENTITY *car_en, AI_ACTION *action)
{
	float max_tyre_acc;
	VECTOR car_xv;
	CAR_MODEL_CONTROL *control;
	float brake_value;
	float steering;
	float accelerator_value;
	DATABASE_CAR *car_data;
	float steering_max;
	float dot_result;

	steering = 0.0f;
	control = CAR_CONTROL_DATA(car_en);
	car_data = (DATABASE_CAR *)CAR_DATA(car_en)->car_data;
	max_tyre_acc = CAR_DATA(car_en)->maximum_deceleration;
	if (max_tyre_acc > 0.0f)
	{
		accelerator_value = action->acceleration / max_tyre_acc;
		accelerator_value = CLAMP(accelerator_value, 0.0f, 1.0f);
		brake_value = (float)fabs(action->braking) / max_tyre_acc;
		brake_value = CLAMP(brake_value, 0.0f, 1.0f);
	}
	else
	{
		accelerator_value = 0.0f;
		brake_value = 0.0f;
	}
	steering_max = get_model_max_steering_angle(car_data->control, 0.0f);
	if (action)
	{
		car_xv = CAR_DATA(car_en)->viewpoint.xv;
		dot_result = vector_xyz_dot_product_function(&car_xv, &action->steering);
		dot_result = CLAMP(dot_result, -steering_max, steering_max);
		steering = dot_result / steering_max;
	}
	else
	{
#line 620 "\fr3\source\entity\mobile\vehicle\car\cr_updt.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("No AI Steering!");
	}
	CAR_DATA(car_en)->accelerator_input = accelerator_value;
	CAR_DATA(car_en)->brake_input = brake_value;
	CAR_DATA(car_en)->steering_input = steering;
	if (accelerator_value > 0.0f)
	{
		control->desired_accelerator = accelerator_value;
		control->desired_brake = 0.0f;
	}
	else
	{
		control->desired_brake = brake_value;
		control->desired_accelerator = 0.0f;
	}
	control->steering = steering;
}

/* The flames of the boost fade in while it's used at speed. */
// FUNCTION: 0x4e0660
void update_car_boost_strength(ENTITY *car_en)
{
	float speed;
	float percentage;
	float strength;
	float boost_time;

	speed = CAR_DATA(car_en)->speed;
	boost_time = CAR_DATA(car_en)->boost_time;
	strength = CAR_DATA(car_en)->super_start_strength;
	if (speed >= 15.0f && boost_time > 0.0f)
	{
		percentage = (speed - 15.0f) / 30.0f;
		percentage = CLAMP(percentage, 0.0f, 1.0f);
		strength += rigid_body_delta_time * 4.0f;
		strength = MIN(strength, 1.0f);
	}
	else
	{
		strength -= rigid_body_delta_time;
		strength = MAX(strength, 0.0f);
	}
	CAR_DATA(car_en)->super_start_strength = strength;
	update_car_boost_flames(car_en);
}

// FUNCTION: 0x4e0750
void update_car_boost_flames(ENTITY *car_en)
{
	CAR_ENTITY *raw = car_en->data;
	CAR_MODEL_CONTROL *control = (CAR_MODEL_CONTROL *)raw->car_model;
	VECTOR position;
	RGB_COLOUR start_colour;
	VECTOR velocity;
	RGB_COLOUR end_colour;
	float start_size;
	float end_size;
	float strength;

	velocity.x = 0.0f;
	velocity.y = 0.0f;
	velocity.z = 0.0f;
	velocity.w = 0.0f;
	strength = CAR_DATA(car_en)->super_start_strength;
	if (strength > 0.0f && control->model->engine_running)
	{
		particle_emitter_enable(raw->left_boost_emitter);
		particle_emitter_enable(raw->right_boost_emitter);
		position.x = control->model->body->position.x + control->model->wheels[2].position.x;
		position.y = control->model->body->position.y + control->model->wheels[2].position.y;
		position.z = control->model->body->position.z + control->model->wheels[2].position.z;
		position.w = control->model->body->position.w + control->model->wheels[2].position.w;
		particle_emitter_set_position(raw->left_boost_emitter, &position);
		position.x = control->model->body->position.x + control->model->wheels[3].position.x;
		position.y = control->model->body->position.y + control->model->wheels[3].position.y;
		position.z = control->model->body->position.z + control->model->wheels[3].position.z;
		position.w = control->model->body->position.w + control->model->wheels[3].position.w;
		particle_emitter_set_position(raw->right_boost_emitter, &position);
		particle_emitter_set_velocity(raw->left_boost_emitter, &velocity);
		particle_emitter_set_velocity(raw->right_boost_emitter, &velocity);
		start_size = RANDOM_FLOAT() * 0.015f + 0.06f;
		end_size = RANDOM_FLOAT() * 0.025f + 0.25f;
		particle_emitter_set_size(raw->left_boost_emitter, 0, start_size, end_size);
		particle_emitter_set_size(raw->right_boost_emitter, 0, start_size, end_size);
		start_colour.r = 0xff;
		start_colour.g = 0xff;
		start_colour.b = 0xff;
		start_colour.a = (unsigned char)(strength * 192.0f);
		end_colour.r = 0x4d;
		end_colour.g = 0xa4;
		end_colour.b = 0xc2;
		end_colour.a = (unsigned char)(strength * 32.0f);
		particle_emitter_set_colour(raw->left_boost_emitter, 0, start_colour, end_colour, 1);
		particle_emitter_set_colour(raw->right_boost_emitter, 0, start_colour, end_colour, 1);
	}
	else
	{
		reset_particle_emitter_type(raw->left_boost_emitter);
		reset_particle_emitter_type(raw->right_boost_emitter);
	}
}

/* The controls of a car driven on another machine go on the way they did between the last two messages. */
// FUNCTION: 0x4e09f0
void update_network_car_steering(ENTITY *car_en)
{
	float interpolant;
	float latest;
	float time;
	float result;
	CAR_ENTITY *raw = car_en->data;
	float time_length;
	float value;
	float previous;
	float difference;
	float previous_time;
	float steering;

	time = NETWORK_CONTROL_DATA(raw)->time;
	previous_time = NETWORK_CONTROL_DATA(raw)->previous_time;
	latest = NETWORK_CONTROL_DATA(raw)->latest[1];
	previous = NETWORK_CONTROL_DATA(raw)->previous[1];
	time_length = time - previous_time;
	if (time_length <= 0.0f)
		interpolant = 0.0f;
	else
		interpolant = (get_network_race_time() - latest) / time_length;
	difference = latest - previous;
	value = latest + difference * interpolant;
	if (previous > 0.0f)
		steering = CLAMP(value, 0.0f, 1.0f);
	else if (previous < 0.0f)
		steering = CLAMP(value, -1.0f, 0.0f);
	else
	{
		if (value < -1.0f)
			result = -1.0f;
		else
			result = value > 1.0f ? 1.0f : value;
		steering = result;
	}
	((CAR_MODEL_CONTROL *)raw->car_model)->steering = steering;
}

// FUNCTION: 0x4e0b40
void update_network_car_brake(ENTITY *car_en)
{
	CAR_ENTITY *raw = car_en->data;
	float time = NETWORK_CONTROL_DATA(raw)->time;
	float time_length;
	float previous_time = NETWORK_CONTROL_DATA(raw)->previous_time;
	float latest = NETWORK_CONTROL_DATA(raw)->latest[2];
	float previous = NETWORK_CONTROL_DATA(raw)->previous[2];
	float value;
	float interpolant;

	time_length = time - previous_time;
	if (time_length <= 0.0f)
		interpolant = 0.0f;
	else
		interpolant = (get_network_race_time() - latest) / time_length;
	value = latest + (latest - previous) * interpolant;
	((CAR_MODEL_CONTROL *)raw->car_model)->brake = CLAMP(value, 0.0f, 1.0f);
}

// FUNCTION: 0x4e0bf0
void update_network_car_accelerator(ENTITY *car_en)
{
	CAR_ENTITY *raw = car_en->data;
	float time = NETWORK_CONTROL_DATA(raw)->time;
	float previous_time = NETWORK_CONTROL_DATA(raw)->previous_time;
	float latest = NETWORK_CONTROL_DATA(raw)->latest[0];
	float interpolant;
	float previous = NETWORK_CONTROL_DATA(raw)->previous[0];
	float value;
	float time_length;

	time_length = time - previous_time;
	if (time_length <= 0.0f)
		interpolant = 0.0f;
	else
		interpolant = (get_network_race_time() - latest) / time_length;
	value = latest + (latest - previous) * interpolant;
	((CAR_MODEL_CONTROL *)raw->car_model)->accelerator = CLAMP(value, 0.0f, 1.0f);
}

/* stops a car whose machine is silent, and fades it out */
// FUNCTION: 0x4e0ca0
void disable_network_car(ENTITY *car_en)
{
	CAR_MODEL_CONTROL *control = CAR_CONTROL_DATA(car_en);

	set_rigid_body_active(control->model, 0);
	stop_car_model(control);
	assign_object_fader(car_en, 4, 1.0f, 1.0f, 0.5f, 1.0f, 0, 0);
}

// FUNCTION: 0x4e0cf0
void enable_network_car(ENTITY *car_en)
{
	set_rigid_body_active(CAR_CONTROL_DATA(car_en)->model, 1);
	assign_object_fader(car_en, 2, 1.0f, 1.0f, 0.5f, 1.0f, network_car_fade_in_finished, car_en);
}

// FUNCTION: 0x4e0d40
void network_car_fade_in_finished(ENTITY *car_en)
{
	CAR_DATA(car_en)->translucency = 1.0f;
	set_application_car_object_translucency_value(car_en, 0, 1.0f);
	set_application_car_object_translucency_value(car_en, 1, 1.0f);
}
