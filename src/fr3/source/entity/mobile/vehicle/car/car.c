/* \fr3\source\entity\mobile\vehicle\car\car.c: moving the parts of a car's model (wheels, hubs, spoiler, lights, exhausts), and the
   small things a car does besides driving. Names are FR2's where it has them. */

#include <math.h>
#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <flares.h>
#include <gameflow.h>
#include <gamepool.h>
#include <gametype.h>
#include <matrix.h>
#include <obj3d.h>
#include <partemit.h>
#include <safemem.h>
#include <safestr.h>
#include <vector.h>
#include "../../../../database/db_car.h"

#define GAME_POOL_CAR 0x21
#define NUM_WHEELS 4
#define NUM_EXHAUSTS 4
#define PLAYER_TWO 1
#define MAX_SESSION_CARS 6
#define PI 3.14159265359
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define RANDOM_NUMBER() (game_random_number_seed = game_random_number_seed * 1103515245 + 12345, (game_random_number_seed >> 16) & 0x7fff)
#define CAR_STATE_PTR(id) ((id) > -1 ? &car_states[id] : NULL)
#define CAR_DATA(en) ((CAR_ENTITY *)(en)->data)
#define GHOST_DATA(en) ((GHOST_ENTITY *)(en)->data)
#define WHEEL_OBJECTS(raw, loop) ((CAR_WHEEL_OBJECTS *)&(raw)->wheel_objects[loop])
#define CAR_DATABASE_DATA(en) ((DATABASE_CAR *)CAR_DATA(en)->car_data)

enum CAR_CONTROL_TYPES
{
	CAR_CONTROL_TYPE_3 = 3,
	CAR_CONTROL_TYPE_PLAYER = 5,
	CAR_CONTROL_TYPE_6
};

/* a part of a model; known members only */
typedef struct
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int data_8_1 : 3;
	unsigned int billboard : 1;
	unsigned int data_8_5 : 27;
	int data_c;
	float x;
	float y;
	float z;
	int data_1c;
	float heading;
	float pitch;
	float roll;
	float intensity;							/* a wheel's brake temperature */
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	int data_0;
	object_3d_id_number scene_id;
	char data_8[0x68];
	unsigned int visible : 1;
	unsigned int data_70_1 : 15;
	unsigned int alpha : 8;
	unsigned int data_70_24 : 8;
} INSTANCE_3D;

typedef struct
{
	INSTANCE_3D *search_object;
	OBJECT_3D_SUB_INSTANCE *result_sub_object;
	int search_depth;
	object_3d_id_number sub_object_id;
	void *object_scene;
	float relative_heading_initial;
	float relative_pitch_initial;
	float relative_roll_initial;
} OBJECT_3D_SUB_OBJECT_SEARCH_DATA;

typedef enum
{
	SUB_OBJECT_SEARCH_RESULT_INVALID,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_PRESENT
} SUB_OBJECT_SEARCH_RESULT_TYPES;

/* the parts of one corner of the car: CAR_ENTITY.data_284 */
typedef struct
{
	unsigned char number_of_hubs;
	unsigned char number_of_wheels;
	unsigned char number_of_suspensions;
	unsigned char number_of_supports;
	OBJECT_3D_SUB_INSTANCE **hubs;
	OBJECT_3D_SUB_INSTANCE **wheels;
	OBJECT_3D_SUB_INSTANCE **suspensions;
	OBJECT_3D_SUB_INSTANCE **moving_wheels;
	OBJECT_3D_SUB_INSTANCE **static_wheels;
	OBJECT_3D_SUB_INSTANCE **supports;
} CAR_WHEEL_OBJECTS;

/* where an exhaust is on the model */
typedef struct
{
	int data_0;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
} OBJECT_3D_LOCATOR;

/* one of the lights of a car's model, in a list */
typedef struct CAR_LIGHT_STRUCT
{
	struct SCENE_LIGHT_STRUCT *light;
	int slot;
	struct CAR_LIGHT_STRUCT *next;
} CAR_LIGHT;

/* known members only */
typedef struct
{
	char data_0[0xc4];
	float rpm;
} CAR_TYRE;

typedef struct
{
	char data_0[0x100];
	CAR_TYRE *tyre;
	char data_104[0x8];
} CAR_WHEEL;

typedef struct
{
	signed char state_index;
	char data_1;
	unsigned char engine_running;
	char data_3[0x99];
	CAR_WHEEL *wheels;
} CAR_MODEL;

/* what CAR_ENTITY.data_c0 points to; known members only */
typedef struct
{
	CAR_MODEL *model;
	char data_4[0xd];
	signed char gear;
	char data_12[0x22];
	float brake_position;
	float hand_brake_position;
	char data_3c[0x20];
	float turbo_pressure;
	char data_60[0x14];
	float boost;
	char data_78[0x1c];
	float accelerator;
} CAR_MODEL_CONTROL;

/* known members only, see model.c */
typedef struct
{
	char data_0[0x240];
	float wheel_height[NUM_WHEELS];
	float wheel_heading[NUM_WHEELS];
	float wheel_camber[NUM_WHEELS];
	float wheel_rpm[NUM_WHEELS];
	float brake_temperature[NUM_WHEELS];
	char data_290[0x50];
	int backfire;
	char data_2e4[0xc];
	float turbo_sound_timer;
	float data_2f4;
	float exhaust_flash_timer;
	char data_2fc[0x20];
} CAR_STATE;

/* a car in a race that is being set up, see race.c */
typedef struct PARTICIPANT_STRUCT
{
	char car_name[64];
	int machine_id;
	int player_index;
	int car_control_type;
	int car_livery_type;
	int team_index;
	int competition_points;
	int participant_index;
	float interpolant;
	float offset;
	DATABASE_CAR *car_data;
	struct PARTICIPANT_STRUCT *next;
} RACE_PARTICIPANT;

extern CAR_STATE car_states[];
extern char *car_wheel_names[];
extern char *car_hub_names[];
extern char *car_suspension_names[];
extern char *car_suspension_support_names[];
extern int game_random_number_seed;
extern float game_delta_time;
extern float rigid_body_delta_time;
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number id, char *name);
extern object_3d_id_number get_object_3d_light_id_from_name(object_3d_id_number id, char *name);
extern struct SCENE_LIGHT_STRUCT *get_3d_scene_light(object_3d_id_number scene_id, unsigned int light_id, int light_depth);
extern void particle_emitter_enable(PARTICLE_EMITTER_TYPE *type);
extern void particle_emitter_set_position(PARTICLE_EMITTER_TYPE *type, VECTOR *position);
extern void particle_emitter_set_spread(PARTICLE_EMITTER_TYPE *type, float spread);
extern void particle_emitter_set_rate(PARTICLE_EMITTER_TYPE *type, float rate);
extern void particle_emitter_set_velocity(PARTICLE_EMITTER_TYPE *type, VECTOR *velocity);
extern void reset_particle_emitter_type(PARTICLE_EMITTER_TYPE *type);
extern void reset_car_wheel_effect_data(void *wheel_effect_data);
extern void record_ghost_key(ENTITY *ghost_en);
extern ENTITY *get_session_entity(void);
extern void bubble_sort(void *data, int count, int size, int (*compare)(ENTITY **a, ENTITY **b));
extern int compare_car_interpolants(ENTITY **a, ENTITY **b);
extern int compare_car_race_positions(ENTITY **a, ENTITY **b);
extern void play_any_sound(int type, VECTOR *position, VECTOR *velocity, float volume);
extern ENTITY *get_drafting_target(void);
extern ENTITY *relay_get_next_car(ENTITY *car_en);
extern void set_application_car_object_translucency_value(ENTITY *en, int player_index, float translucency);
extern float vector_xyz_sqr_range(VECTOR *v1, VECTOR *v2);
extern void *get_network_race_session(void);
extern int get_network_session_criteria(void *session, int index);

void animate_spoiler(ENTITY *car_en, float time);
void animate_suspension(ENTITY *en, int loop, float wheel_heading, float wheel_camber, float position, DATABASE_TYRE *tyre_data);
void animate_hubs(ENTITY *en, int loop, float wheel_heading, float wheel_spacing, float wheel_camber, float position);
void animate_wheels(ENTITY *en, int loop, float delta_angle, int wheel_moving_state, float wheel_heading, float brake_temp);
void animate_brake_and_reverse_lights(ENTITY *en, float time);
void animate_exhaust_emitter(ENTITY *car_en);
void animate_exhaust_flash(ENTITY *car_en);
void set_best_ghost_record(ENTITY *ghost_en);
int car_has_exhaust_flash(ENTITY *car_en);
int get_car_is_network_player(ENTITY *car_en);
void update_car_translucency(ENTITY *car_en);

int show_static_wheels = 0;

// FUNCTION: 0x4dc280
void animate_car_object(ENTITY *car_en, float time)
{
	float delta_angle[NUM_WHEELS];
	int wheel_moving_state;
	float factor;
	DATABASE_SETUP *car_setup_data;
	CAR_STATE *physics_data;
	int physics_id;
	DATABASE_TYRE *tyre_data;
	float wheel_heading[NUM_WHEELS];
	DATABASE_CAR *car_data;
	float brake_temp[NUM_WHEELS];
	float wheel_camber[NUM_WHEELS];
	float wheel_rpm;
	CAR_ENTITY *raw;
	int wheel_loop;
	float position[NUM_WHEELS];
	float wheel_spacing[NUM_WHEELS];
	int axel_loop;

	car_setup_data = CAR_DATABASE_DATA(car_en)->setup;
	raw = car_en->data;
	physics_id = CAR_DATA(car_en)->physics_id;
	physics_data = CAR_STATE_PTR(physics_id);
	factor = time * (float)(2.0 * PI / 60.0);
	for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
	{
		axel_loop = wheel_loop < 2 ? 1 : 2;
		car_data = CAR_DATABASE_DATA(car_en);
		tyre_data = ((DATABASE_TYRE **)&car_data->unknown)[axel_loop];
		delta_angle[wheel_loop] = physics_data->wheel_rpm[wheel_loop];
		delta_angle[wheel_loop] *= factor;
		wheel_heading[wheel_loop] = physics_data->wheel_heading[wheel_loop];
		wheel_camber[wheel_loop] = physics_data->wheel_camber[wheel_loop];
		position[wheel_loop] = physics_data->wheel_height[wheel_loop] + tyre_data->radius;
		wheel_spacing[wheel_loop] = (&car_setup_data->wheel_spacing.unknown)[axel_loop];
		if (wheel_loop == 0 || wheel_loop == 2)
			wheel_spacing[wheel_loop] *= -1.0;
		brake_temp[wheel_loop] = physics_data->brake_temperature[wheel_loop];
	}
	raw = car_en->data;
	for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
	{
		animate_hubs(car_en, wheel_loop, wheel_heading[wheel_loop], wheel_spacing[wheel_loop], wheel_camber[wheel_loop],
			position[wheel_loop]);
		*(int *)&wheel_rpm = *(int *)&((CAR_MODEL_CONTROL *)raw->car_model)->model->wheels[wheel_loop].tyre->rpm;
		wheel_moving_state = (float)fabs(wheel_rpm) <= 200.0f;
		brake_temp[wheel_loop] = CLAMP(brake_temp[wheel_loop], 0.0f, 1.0f);
		animate_wheels(car_en, wheel_loop, delta_angle[wheel_loop], wheel_moving_state, wheel_heading[wheel_loop], brake_temp[wheel_loop]);
		if (WHEEL_OBJECTS(raw, wheel_loop)->number_of_suspensions > 0)
		{
			axel_loop = wheel_loop < 2 ? 1 : 2;
			/* source uncertain: the test is always true and leaves no code, but the stack slots need it */
			if (axel_loop)
			{
				car_data = CAR_DATABASE_DATA(car_en);
				tyre_data = ((DATABASE_TYRE **)&car_data->unknown)[axel_loop];
			}
			animate_suspension(car_en, wheel_loop, wheel_heading[wheel_loop], wheel_camber[wheel_loop], position[wheel_loop],
				tyre_data);
		}
	}
	animate_brake_and_reverse_lights(car_en, time);
	animate_exhaust_emitter(car_en);
	if (car_has_exhaust_flash(car_en))
		animate_exhaust_flash(car_en);
	if (raw->spoiler_depth > 0)
		animate_spoiler(car_en, time);
}

/* The spoiler comes up at speed. */
// FUNCTION: 0x4dc520
void animate_spoiler(ENTITY *car_en, float time)
{
	float delta;
	CAR_MODEL_CONTROL *control;
	float target_pitch;
	int depth;
	CAR_ENTITY *raw;
	float difference;
	float speed;
	float pitch;

	raw = car_en->data;
	control = (CAR_MODEL_CONTROL *)raw->car_model;
	speed = raw->speed;
	if (speed > 25.0f && control->gear > 0)
		target_pitch = 0.5f;
	else
		target_pitch = 0.0f;
	pitch = ((OBJECT_3D_SUB_INSTANCE **)raw->spoilers)[0]->pitch;
	difference = target_pitch - pitch;
	delta = MIN(time, (float)fabs(difference));
	delta = delta * (difference >= 0.0f ? 1.0f : -1.0f);
	for (depth = 0; depth < raw->spoiler_depth; depth++)
		((OBJECT_3D_SUB_INSTANCE **)raw->spoilers)[depth]->pitch += delta;
}

// FUNCTION: 0x4dc610
void animate_suspension(ENTITY *en, int loop, float wheel_heading, float wheel_camber, float position, DATABASE_TYRE *tyre_data)
{
	float roll;
	float distance_from_car;
	CAR_ENTITY *car_raw;
	int number_of_objects;
	int depth;

	car_raw = en->data;
	distance_from_car = 0.0f;
	switch (loop)
	{
		case 0:
			distance_from_car = -0.5f;
			break;
		case 1:
			distance_from_car = 0.5f;
			break;
		case 2:
			distance_from_car = -1.0f;
			break;
		case 3:
			distance_from_car = 1.0f;
			break;
		default:
#line 375 "\fr3\source\entity\mobile\vehicle\car\car.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Car wheel not found %d", loop);
			break;
	}
	position -= tyre_data->radius;
	roll = (float)atan(position / distance_from_car);
	number_of_objects = WHEEL_OBJECTS(car_raw, loop)->number_of_suspensions;
	for (depth = 0; depth < number_of_objects; depth++)
	{
		OBJECT_3D_SUB_INSTANCE *suspension = WHEEL_OBJECTS(car_raw, loop)->suspensions[depth];

		if (loop < 2)
		{
			OBJECT_3D_SUB_INSTANCE *hub = WHEEL_OBJECTS(car_raw, loop)->hubs[depth];
			OBJECT_3D_SUB_INSTANCE *support = WHEEL_OBJECTS(car_raw, loop)->supports[depth];
			VIEWPOINT trans_mat;
			VIEWPOINT mat;

			set_4d_identity_matrix(&mat);
			get_3d_transformation_matrix(&mat, hub->heading, 0.0f, -hub->roll);
			get_4d_transpose_matrix(&trans_mat, &mat);
			support->heading = (float)atan2(trans_mat.zv.x, trans_mat.zv.z);
			support->pitch = -(float)asin(trans_mat.zv.y);
			support->roll = -(float)atan2(-trans_mat.xv.y, trans_mat.yv.y);
		}
		suspension->roll = roll;
	}
}

// FUNCTION: 0x4dc780
void animate_hubs(ENTITY *en, int loop, float wheel_heading, float wheel_spacing, float wheel_camber, float position)
{
	int depth;
	int number_of_objects;
	CAR_ENTITY *car_raw;
	float distance_from_car = wheel_spacing;

	car_raw = en->data;
	number_of_objects = WHEEL_OBJECTS(car_raw, loop)->number_of_hubs;
	for (depth = 0; depth < number_of_objects; depth++)
	{
		OBJECT_3D_SUB_INSTANCE *hub = WHEEL_OBJECTS(car_raw, loop)->hubs[depth];

		hub->roll = wheel_camber;
		hub->y = position;
		distance_from_car = wheel_spacing;
		if ((float)fabs(wheel_spacing) > 0.0f)
			hub->x = distance_from_car;
		hub->heading = wheel_heading;
	}
}

// FUNCTION: 0x4dc800
void animate_wheels(ENTITY *en, int loop, float delta_angle, int wheel_moving_state, float wheel_heading, float brake_temp)
{
	int depth;
	int number_of_objects;
	CAR_ENTITY *car_raw = en->data;

	number_of_objects = WHEEL_OBJECTS(car_raw, loop)->number_of_wheels;
	for (depth = 0; depth < number_of_objects; depth++)
	{
		OBJECT_3D_SUB_INSTANCE *wheel = WHEEL_OBJECTS(car_raw, loop)->wheels[depth];
		OBJECT_3D_SUB_INSTANCE *moving_wheel;
		OBJECT_3D_SUB_INSTANCE *static_wheel;

		wheel->pitch += delta_angle;
		wheel->roll = 0.0f;
		while (wheel->pitch > (float)PI)
			wheel->pitch -= 2.0 * PI;
		while (wheel->pitch < -PI)
			wheel->pitch += 2.0 * PI;
		wheel->x = 0.0f;
		wheel->intensity = brake_temp;
		moving_wheel = WHEEL_OBJECTS(car_raw, loop)->moving_wheels[depth];
		static_wheel = WHEEL_OBJECTS(car_raw, loop)->static_wheels[depth];
		if (moving_wheel)
			moving_wheel->visible = ~wheel_moving_state;
		if (static_wheel)
			static_wheel->visible = wheel_moving_state;
		if (show_static_wheels)
		{
			if (moving_wheel)
				moving_wheel->visible = 0;
			if (static_wheel)
				static_wheel->visible = 1;
		}
	}
}

// FUNCTION: 0x4dc920
void set_show_static_wheels_flag(int flag)
{
	show_static_wheels = flag;
}

// FUNCTION: 0x4dc930
void animate_brake_and_reverse_lights(ENTITY *en, float time)
{
	CAR_MODEL_CONTROL *car_model;
	CAR_ENTITY *car_raw;
	int depth;
	int brake_flag;
	int reverse_lights_flag;

	reverse_lights_flag = 0;
	car_raw = en->data;
	brake_flag = car_raw->brake_lights_on;
	car_model = (CAR_MODEL_CONTROL *)car_raw->car_model;
	if (car_model->gear == -1 || (car_model->hand_brake_position > 0.0f && car_model->brake_position == 0.0f))
		brake_flag = 0;
	if (brake_flag)
		CAR_DATA(en)->brake_light_strength = 1.0f;
	else if (!brake_flag && car_raw->brake_light_strength > 0.0f)
	{
		car_raw->brake_light_strength -= time * 6.5f;
		car_raw->brake_light_strength = CLAMP(car_raw->brake_light_strength, 0.0f, 1.0f);
	}
	if (((CAR_MODEL_CONTROL *)car_raw->car_model)->gear == -1)
		reverse_lights_flag = 1;
	for (depth = 0; depth < car_raw->brake_lights_on_depth; depth++)
		((OBJECT_3D_SUB_INSTANCE **)car_raw->brake_lights_on_list)[depth]->visible = brake_flag;
	for (depth = 0; depth < car_raw->brake_lights_off_depth; depth++)
		((OBJECT_3D_SUB_INSTANCE **)car_raw->brake_lights_off_list)[depth]->visible = ~brake_flag;
	for (depth = 0; depth < car_raw->reverse_lights_on_depth; depth++)
		((OBJECT_3D_SUB_INSTANCE **)car_raw->reverse_lights_on_list)[depth]->visible = reverse_lights_flag;
	for (depth = 0; depth < car_raw->reverse_lights_off_depth; depth++)
		((OBJECT_3D_SUB_INSTANCE **)car_raw->reverse_lights_off_list)[depth]->visible = ~reverse_lights_flag;
}

// FUNCTION: 0x4dcb00
void animate_exhaust_emitter(ENTITY *car_en)
{
	float velocity_scale_factor;
	CAR_MODEL_CONTROL *car_model;
	VIEWPOINT world_exhaust_matrix;
	DATABASE_ENGINE *engine_data;
	float master_scale_factor;
	OBJECT_3D_LOCATOR *exhaust;
	int index;
	VECTOR velocity;
	VECTOR car_velocity;
	CAR_ENTITY *car_raw;
	float emitter_speed;
	float velocity_rising;
	VIEWPOINT attitude;
	VIEWPOINT model_exhaust_matrix;

	car_raw = car_en->data;
	car_model = (CAR_MODEL_CONTROL *)car_raw->car_model;
	if (car_model->model->engine_running && (float)fabs(car_raw->speed) < 10.0f && ((INSTANCE_3D *)car_raw->instance)->visible &&
		((INSTANCE_3D *)car_raw->instance)->alpha > 128.0f && car_raw->visibility_flags)
	{
		for (index = 0; index < car_raw->number_of_flares; index++)
		{
			particle_emitter_enable(car_raw->flares[index]);
			copy_matrix(&attitude, &CAR_DATA(car_en)->viewpoint);
			exhaust = car_raw->exhausts[index];
			get_4d_transformation_matrix(&model_exhaust_matrix, exhaust->heading, exhaust->pitch, exhaust->roll, exhaust->x, exhaust->y,
				exhaust->z);
			multiply_4d_matrix_matrix(&world_exhaust_matrix, &model_exhaust_matrix, &attitude);
			particle_emitter_set_position(car_raw->flares[index], &world_exhaust_matrix.position);
			engine_data = CAR_DATABASE_DATA(car_en)->engine;
			emitter_speed = CAR_DATA(car_en)->engine_rpm;
			emitter_speed /= engine_data->max_rpm;
			velocity.x = 0.0f;
			velocity.y = 0.0f;
			velocity.z = 0.0f;
			velocity.w = 0.0f;
			velocity_rising = 1.0f - emitter_speed;
			if (car_model->accelerator > 0.5f)
			{
				velocity.x = world_exhaust_matrix.zv.x;
				velocity.y = world_exhaust_matrix.zv.y;
				velocity.z = world_exhaust_matrix.zv.z;
				velocity.w = world_exhaust_matrix.zv.w;
				velocity.x *= 4.0f;
				velocity.y *= 4.0f;
				velocity.z *= 4.0f;
				velocity.w *= 4.0f;
			}
			else
			{
				velocity_scale_factor = emitter_speed * 4.0f;
				velocity.x = world_exhaust_matrix.zv.x;
				velocity.y = world_exhaust_matrix.zv.y;
				velocity.z = world_exhaust_matrix.zv.z;
				velocity.w = world_exhaust_matrix.zv.w;
				velocity.x *= velocity_scale_factor;
				velocity.y *= velocity_scale_factor;
				velocity.z *= velocity_scale_factor;
				velocity.w *= velocity_scale_factor;
			}
			car_velocity = CAR_DATA(car_en)->velocity;
			velocity.x += car_velocity.x;
			velocity.y += car_velocity.y;
			velocity.z += car_velocity.z;
			velocity.w += car_velocity.w;
			velocity.y = velocity_rising;
			master_scale_factor = emitter_speed * 5.0f + 9.0f;
			particle_emitter_set_spread(car_raw->flares[index], (1.0f - emitter_speed) * 0.5f);
			particle_emitter_set_rate(car_raw->flares[index], master_scale_factor);
			particle_emitter_set_velocity(car_raw->flares[index], &velocity);
		}
	}
	else
	{
		for (index = 0; index < car_raw->number_of_flares; index++)
			reset_particle_emitter_type(car_raw->flares[index]);
	}
}

/* A backfire's flame: four pictures, one after the other. */
// FUNCTION: 0x4dcdb0
void animate_exhaust_flash(ENTITY *car_en)
{
	int exhaust_flag;
	int depth;
	int frame_loop;
	int physics_id;
	int frame;
	CAR_STATE *physics_data;
	int depth2;
	CAR_ENTITY *car_raw;

	car_raw = car_en->data;
	physics_id = car_raw->physics_id;
	physics_data = CAR_STATE_PTR(physics_id);
	frame = -1;
	if (physics_data->exhaust_flash_timer > 0.0f)
	{
		double time = 1.0f / 6.0f - physics_data->exhaust_flash_timer;

		if (time < 1.0 / 30.0)
			frame = 0;
		else if (time < 2.0 / 30.0)
			frame = 1;
		else if (time < 3.0 / 30.0)
			frame = 2;
		else if (time < 4.0 / 30.0)
			frame = 3;
	}
	for (frame_loop = 0; frame_loop < NUM_EXHAUSTS; frame_loop += 1)
	{
		exhaust_flag = 0;
		if (frame == frame_loop)
			exhaust_flag = 1;
		for (depth = 0; depth < car_raw->left_exhaust_flash_depth[frame_loop]; depth++)
		{
			((OBJECT_3D_SUB_INSTANCE **)car_raw->left_exhaust_flash[frame_loop])[depth]->visible = exhaust_flag;
			((OBJECT_3D_SUB_INSTANCE **)car_raw->left_exhaust_flash[frame_loop])[depth]->billboard = 1;
		}
		for (depth2 = 0; depth2 < car_raw->right_exhaust_flash_depth[frame_loop]; depth2++)
		{
			((OBJECT_3D_SUB_INSTANCE **)car_raw->right_exhaust_flash[frame_loop])[depth2]->visible = exhaust_flag;
			((OBJECT_3D_SUB_INSTANCE **)car_raw->right_exhaust_flash[frame_loop])[depth2]->billboard = 1;
		}
	}
}

// FUNCTION: 0x4dcf80
void reset_car_effects(ENTITY *car_en)
{
	CAR_ENTITY *raw;
	int loop;
	void *wheel_effects;

	raw = car_en->data;
	if (raw->wheel_effects)
		reset_car_wheel_effect_data(raw->wheel_effects);
	reset_particle_emitter_type(raw->left_boost_emitter);
	reset_particle_emitter_type(raw->right_boost_emitter);
	for (loop = 0; loop < raw->number_of_flares; loop++)
		reset_particle_emitter_type(raw->flares[loop]);
}

/* A new lap: keeps the ghost that was recorded if it was faster, and starts the next recording. */
// FUNCTION: 0x4dcfe0
void compare_and_set_current_ghost_record_with_best_ghost_record(ENTITY *car_en)
{
	ENTITY *ghost_en = fn_get_entity_first_child[car_en->type][LIST_TYPE_GHOST](car_en, LIST_TYPE_GHOST);
	GHOST_ENTITY *ghost_raw = ghost_en->data;
	ENTITY *en = ghost_en;
	CAR_ENTITY *car_raw = car_en->data;
	float total_interpolant = car_raw->total_interpolant;

	if (ghost_raw->lap_interpolant + 0.5f < total_interpolant)
	{
		if (ghost_raw->lap_time < ghost_raw->best_lap_time && total_interpolant > 0.5f && GHOST_DATA(ghost_en)->playback_valid)
			set_best_ghost_record(ghost_en);
		if (!ghost_raw->playback_valid && total_interpolant > 0.5f)
		{
			int record_index = GHOST_DATA(ghost_en)->record_index;

			if (record_index < NUMBER_OF_GHOST_KEYS)
				record_ghost_key(ghost_en);
			set_best_ghost_record(ghost_en);
		}
		GHOST_DATA(ghost_en)->playback_index = 0;
		GHOST_DATA(ghost_en)->playback_timer = ghost_raw->playback_time[0];
		GHOST_DATA(ghost_en)->record_index = 0;
		GHOST_DATA(ghost_en)->lap_time = 0.0f;
		GHOST_DATA(ghost_en)->record_timer = 0.0f;
		GHOST_DATA(ghost_en)->next_record_time = 0.0f;
		ghost_raw->playback_active = 1;
		ghost_raw->lap_interpolant = total_interpolant;
	}
}

// FUNCTION: 0x4dd110
void set_best_ghost_record(ENTITY *ghost_en)
{
	GHOST_ENTITY *ghost_raw = ghost_en->data;
	int number_of_keys = ghost_raw->record_index;

	ghost_raw->best_lap_time = ghost_raw->lap_time;
	GHOST_DATA(ghost_en)->number_of_playback_keys = number_of_keys - 1;
	((INSTANCE_3D *)ghost_raw->object)->visible = 1;
	memcpy(ghost_raw->playback_position, ghost_raw->record_position, number_of_keys * sizeof(VECTOR));
	memcpy(ghost_raw->playback_rotation, ghost_raw->record_rotation, number_of_keys * sizeof(VECTOR));
	memcpy(ghost_raw->playback_time, ghost_raw->record_time, number_of_keys * sizeof(float));
	ghost_raw->playback_valid = 1;
}

/* Picks a livery that no player's car has yet. mode: 2 the first one, 3 a random one, otherwise the next. */
// FUNCTION: 0x4dd1c0
int get_valid_car_livery_type_for_car(RACE_PARTICIPANT *participant_list, int number_of_players, DATABASE_CAR *car_data, int mode)
{
	static int random;
	int car_livery_type;
	int livery_loop;

	if (car_data->number_of_liveries > number_of_players && mode != 2)
	{
		RACE_PARTICIPANT *participant;
		int number_available = 0;
		int number_of_liveries = 0;
		int selected;
		int index;
		int available_liveries[MAX_CAR_LIVERIES];
		int car_liveries[MAX_CAR_LIVERIES];

		memset(available_liveries, 0, sizeof(available_liveries));
		for (livery_loop = 0; livery_loop < car_data->number_of_liveries; livery_loop++)
		{
			car_livery_type = car_data->liveries[livery_loop].type;
			car_liveries[car_livery_type] = 1;
			available_liveries[car_livery_type] = 1;
			number_available++;
			number_of_liveries++;
		}
		for (participant = participant_list; participant; participant = participant->next)
		{
			if (participant->car_control_type == CAR_CONTROL_TYPE_PLAYER || participant->car_control_type == CAR_CONTROL_TYPE_6)
			{
				if (car_data == participant->car_data && participant->car_livery_type)
				{
					available_liveries[participant->car_livery_type] = 0;
					number_available--;
				}
			}
		}
		if (mode == 3)
			random = RANDOM_NUMBER();
		else
			random++;
		if (number_available > 0)
			random %= number_available;
		else
			random %= number_of_liveries;
		selected = random;
		index = 0;
		for (livery_loop = 0; livery_loop < MAX_CAR_LIVERIES; livery_loop++)
		{
			if (available_liveries[livery_loop])
			{
				if (index == selected)
				{
					selected = livery_loop;
					break;
				}
				index++;
			}
		}
		car_livery_type = selected;
	}
	else
	{
		if (mode != 2)
		{
			if (mode == 3)
				random = RANDOM_NUMBER();
			else
				random++;
			random %= car_data->number_of_liveries;
			car_livery_type = car_data->liveries[random].type;
		}
		else
			return car_data->liveries[0].type;
	}
	return car_livery_type;
}

/* Puts the session's cars in order along the track and gives each its position in the race. */
/* source uncertain (docs/uncertain-matches.md) */
// FUNCTION: 0x4dd360
void sort_session_cars(void)
{
	ENTITY *session_en = get_session_entity();
	int number_of_cars = 0;
	ENTITY *pred;
	ENTITY *cars[MAX_SESSION_CARS];
	ENTITY *car_en;
	float unused;
	int loop;

	car_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
	while (car_en)
	{
		ENTITY *current = car_en;

		cars[number_of_cars] = current;
		if (!session_en)
			unused = 0.0f;
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
		number_of_cars++;
		delete_entity_from_parents_child_list(current, LIST_TYPE_SESSION_CAR);
	}
	bubble_sort(cars, number_of_cars, sizeof(ENTITY *), compare_car_interpolants);
	pred = NULL;
	for (loop = 0; loop < number_of_cars; loop++)
	{
		insert_entity_into_parents_child_list(cars[loop], LIST_TYPE_SESSION_CAR, session_en, pred);
		pred = cars[loop];
	}
	bubble_sort(cars, number_of_cars, sizeof(ENTITY *), compare_car_race_positions);
	for (loop = 0; loop < number_of_cars; loop++)
	{
		if (cars[loop])
			CAR_DATA(cars[loop])->position = loop + 1;
	}
}

/* The turbo's dump valve and the exhaust's bangs. */
// FUNCTION: 0x4dd480
void update_car_engine_effects(ENTITY *car_en)
{
	int control_type;
	CAR_STATE *physics_data;
	float time;
	DATABASE_CAR *car_data;
	int physics_id;
	CAR_MODEL *model;
	CAR_MODEL_CONTROL *control;

	car_data = CAR_DATABASE_DATA(car_en);
	control = (CAR_MODEL_CONTROL *)CAR_DATA(car_en)->car_model;
	model = control->model;
	physics_id = model->state_index;
	physics_data = CAR_STATE_PTR(physics_id);
	time = game_delta_time;
	control_type = CAR_DATA(car_en)->control_type;
	if (control_type == CAR_CONTROL_TYPE_PLAYER && car_data->engine->aspiration_type == 1 && physics_data->turbo_sound_timer == 0.0f &&
		control->turbo_pressure < -(car_data->engine->max_turbo_pressure * 0.7f))
	{
		VECTOR *position = &CAR_DATA(car_en)->viewpoint.position;
		VECTOR *velocity = &CAR_DATA(car_en)->velocity;

		play_any_sound(RANDOM_NUMBER() % 2 + 7, position, velocity, 1.0f);
		physics_data->turbo_sound_timer = 1.0f;
	}
	if (car_has_exhaust_flash(car_en))
	{
		if (physics_data->backfire && physics_data->exhaust_flash_timer == 0.0f)
		{
			if (control_type == CAR_CONTROL_TYPE_PLAYER)
			{
				VECTOR *position = &CAR_DATA(car_en)->viewpoint.position;
				VECTOR *velocity = &CAR_DATA(car_en)->velocity;

				play_any_sound(RANDOM_NUMBER() % 5 + 1, position, velocity, 1.0f);
			}
			physics_data->exhaust_flash_timer = 1.0f / 6.0f;
		}
		if (physics_data->exhaust_flash_timer != 0.0f)
		{
			physics_data->exhaust_flash_timer -= time;
			physics_data->exhaust_flash_timer = physics_data->exhaust_flash_timer < 0.0f ? 0.0f : physics_data->exhaust_flash_timer;
		}
	}
	if (physics_data->turbo_sound_timer != 0.0f)
	{
		physics_data->turbo_sound_timer -= time;
		physics_data->turbo_sound_timer = physics_data->turbo_sound_timer < 0.0f ? 0.0f : physics_data->turbo_sound_timer;
	}
	if (physics_data->data_2f4 != 0.0f)
	{
		physics_data->data_2f4 -= time;
		physics_data->data_2f4 = physics_data->data_2f4 < 0.0f ? 0.0f : physics_data->data_2f4;
	}
}

// FUNCTION: 0x4dd6f0
void use_car_boost(ENTITY *car_en)
{
	if (get_gameflow_race_state() == 3)
	{
		CAR_ENTITY *raw = car_en->data;
		float boost_time = raw->boost_time;
		int number_of_boosts = raw->number_of_boosts;

		if (number_of_boosts > 0 && boost_time == 0.0f)
		{
			raw->boost_time = 7.0f;
			number_of_boosts--;
			CAR_DATA(car_en)->number_of_boosts = number_of_boosts;
			CAR_DATA(car_en)->car_model->boost = 2.0f;
		}
	}
}

// FUNCTION: 0x4dd750
void update_car_boost(ENTITY *car_en)
{
	CAR_CONTROL *control = CAR_DATA(car_en)->car_model;

	if (get_gameflow_race_state() != 3)
	{
		CAR_DATA(car_en)->boost_time = 0.0f;
		control->boost = 0.0f;
	}
	else
	{
		float boost_time = CAR_DATA(car_en)->boost_time;

		if (boost_time > 0.0f)
		{
			boost_time -= rigid_body_delta_time;
			boost_time = boost_time < 0.0f ? 0.0f : boost_time;
			CAR_DATA(car_en)->boost_time = boost_time;
			if (boost_time == 0.0f)
				control->boost = 0.0f;
		}
	}
}

// FUNCTION: 0x4dd7e0
int get_car_player_names_visible(void)
{
	return get_gameflow_gameflow_type() == 6;
}

// FUNCTION: 0x4dd800
int get_car_is_network_player(ENTITY *car_en)
{
	return CAR_DATA(car_en)->control_type == CAR_CONTROL_TYPE_3;
}

/* The name of the player that drives it, in a network race. */
// FUNCTION: 0x4dd820
wchar_t *get_car_player_name(ENTITY *car_en)
{
	wchar_t *name;

	if (get_car_is_network_player(car_en))
		name = CAR_DATA(car_en)->player_name;
	else
		name = NULL;
	return name;
}

/* Whether this is the car that the player seen by the camera follows. */
// FUNCTION: 0x4dd840
int get_car_needs_target_icon(ENTITY *camera_en, ENTITY *en)
{
	int result = 0;

	if (en->type == ENTITY_TYPE_CAR)
	{
		ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
		ENTITY *car_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

		if (CAR_DATA(car_en)->control_type == CAR_CONTROL_TYPE_PLAYER && car_en != en)
		{
			ENTITY *target_en;

			switch (get_gameflow_gameplay_type())
			{
				case 6:
					target_en = get_drafting_target();
					if (target_en && en == target_en)
						result = 1;
					break;
				case 8:
					target_en = relay_get_next_car(car_en);
					if (target_en && en == target_en)
						result = 1;
					break;
			}
		}
	}
	return result;
}

// FUNCTION: 0x4dd900
int get_car_needs_player_icon(ENTITY *camera_en, ENTITY *en)
{
	int result = 0;

	if (en->type == ENTITY_TYPE_CAR && get_gameflow_gameflow_type() == 3)
	{
		ENTITY *director_en = fn_get_entity_parent[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](camera_en, LIST_TYPE_DIRECTOR_CAMERA);
		ENTITY *car_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en,
			LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

		if (car_en != en && CAR_DATA(en)->control_type == CAR_CONTROL_TYPE_PLAYER)
			result = 1;
	}
	return result;
}

/* Finds every copy of a part. */
// FUNCTION: 0x4dd980
OBJECT_3D_SUB_INSTANCE **init_sub_object(object_3d_id_number database_id, INSTANCE_3D *inst3d, char *sub_object_name,
	unsigned char *sub_inst3d_depth, int visible)
{
	int depth = 0;
	object_3d_id_number sub_index;
	char buffer[32];
	OBJECT_3D_SUB_INSTANCE **sub_inst3d = NULL;
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;

	safe_sprintf(buffer, sizeof(buffer), "%s", sub_object_name);
	sub_index = get_object_3d_sub_object_id_from_name(database_id, buffer);
	if (OBJECT_3D_ID_VALID(sub_index))
	{
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index;
		}
	}
	if (depth > 0)
	{
		*sub_inst3d_depth = depth;
		sub_inst3d = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		depth = 0;
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			sub_inst3d[depth] = search.result_sub_object;
			sub_inst3d[depth]->visible = visible;
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index;
		}
	}
	return sub_inst3d;
}

// FUNCTION: 0x4dda90
void init_wheel_and_hub_sub_objects(object_3d_id_number database_id, int loop, INSTANCE_3D *inst3d, CAR_WHEEL_OBJECTS *cached_data)
{
	object_3d_id_number sub_index;
	object_3d_id_number sub_index2;
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA sub_search;
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;
	int depth;
	object_3d_id_number sub_index4;
	object_3d_id_number sub_index3;

	sub_index = get_object_3d_sub_object_id_from_name(database_id, car_wheel_names[loop]);
	depth = 0;
	if (OBJECT_3D_ID_VALID(sub_index))
	{
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index;
		}
	}
	if (depth > 0)
	{
		cached_data->number_of_wheels = depth;
		cached_data->wheels = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		cached_data->moving_wheels = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		cached_data->static_wheels = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		memset(cached_data->wheels, 0, depth * sizeof(OBJECT_3D_SUB_INSTANCE *));
		memset(cached_data->moving_wheels, 0, depth * sizeof(OBJECT_3D_SUB_INSTANCE *));
		memset(cached_data->static_wheels, 0, depth * sizeof(OBJECT_3D_SUB_INSTANCE *));
		depth = 0;
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			cached_data->wheels[depth] = search.result_sub_object;
			cached_data->static_wheels[depth] = NULL;
			cached_data->moving_wheels[depth] = NULL;
			sub_search.search_depth = 0;
			sub_search.sub_object_id = get_object_3d_sub_object_id_from_name(database_id, "WHEEL_STATIC");
			if (find_object_3d_sub_object_from_sub_object(&search, &sub_search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
				cached_data->static_wheels[depth] = sub_search.result_sub_object;
			sub_search.search_depth = 0;
			sub_search.sub_object_id = get_object_3d_sub_object_id_from_name(database_id, "WHEEL_MOVING");
			if (find_object_3d_sub_object_from_sub_object(&search, &sub_search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
				cached_data->moving_wheels[depth] = sub_search.result_sub_object;
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index;
		}
	}
	sub_index2 = get_object_3d_sub_object_id_from_name(database_id, car_hub_names[loop]);
	depth = 0;
	if (OBJECT_3D_ID_VALID(sub_index2))
	{
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index2;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index2;
		}
	}
	if (depth > 0)
	{
		cached_data->number_of_hubs = depth;
		cached_data->hubs = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		depth = 0;
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index2;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			cached_data->hubs[depth] = search.result_sub_object;
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index2;
		}
	}
	sub_index3 = get_object_3d_sub_object_id_from_name(database_id, car_suspension_names[loop]);
	depth = 0;
	if (OBJECT_3D_ID_VALID(sub_index3))
	{
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index3;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index3;
		}
	}
	if (depth > 0)
	{
		cached_data->number_of_suspensions = depth;
		cached_data->suspensions = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
		depth = 0;
		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index3;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			cached_data->suspensions[depth] = search.result_sub_object;
			depth++;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index3;
		}
	}
	if (loop < 2)
	{
		sub_index4 = get_object_3d_sub_object_id_from_name(database_id, car_suspension_support_names[loop]);
		depth = 0;
		if (OBJECT_3D_ID_VALID(sub_index4))
		{
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index4;
			while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
			{
				depth++;
				search.search_object = inst3d;
				search.search_depth = depth;
				search.sub_object_id = sub_index4;
			}
		}
		if (depth > 0)
		{
			cached_data->number_of_supports = depth;
			cached_data->supports = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), depth * sizeof(OBJECT_3D_SUB_INSTANCE *), 0);
			depth = 0;
			search.search_object = inst3d;
			search.search_depth = depth;
			search.sub_object_id = sub_index4;
			while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
			{
				cached_data->supports[depth] = search.result_sub_object;
				depth++;
				search.search_object = inst3d;
				search.search_depth = depth;
				search.sub_object_id = sub_index4;
			}
		}
	}
}

/* Every light of the model with a name, in a list. */
// FUNCTION: 0x4ddec0
CAR_LIGHT *init_light_flare_list(INSTANCE_3D *inst3d, char *light_name)
{
	int depth;
	CAR_LIGHT *light_list = NULL;
	object_3d_id_number light_id = get_object_3d_light_id_from_name(inst3d->scene_id, light_name);

	if (OBJECT_3D_ID_VALID(light_id))
	{
		struct SCENE_LIGHT_STRUCT *light;

		depth = 0;
		light = get_3d_scene_light(inst3d->scene_id, light_id, depth);
		while (light)
		{
			CAR_LIGHT *new_car_light = (CAR_LIGHT *)get_car_light_slot();

			new_car_light->light = light;
			new_car_light->slot = get_number_of_car_light_slots();
			new_car_light->next = light_list;
			light_list = new_car_light;
			depth++;
			light = get_3d_scene_light(inst3d->scene_id, light_id, depth);
		}
	}
	return light_list;
}

// FUNCTION: 0x4ddf80
void set_sub_object_visibility(object_3d_id_number database_id, INSTANCE_3D *inst3d, char *sub_object_name, int visible)
{
	int depth = 0;
	int flag;
	object_3d_id_number sub_index = get_object_3d_sub_object_id_from_name(database_id, sub_object_name);

	flag = visible;
	if (OBJECT_3D_ID_VALID(sub_index))
	{
		OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;

		search.search_object = inst3d;
		search.search_depth = depth;
		search.sub_object_id = sub_index;
		while (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
		{
			search.result_sub_object->visible = flag;
			depth++;
			search.search_depth = depth;
		}
	}
}

// FUNCTION: 0x4de010
int car_has_exhaust_flash(ENTITY *car_en)
{
	CAR_ENTITY *raw = car_en->data;

	if (raw->left_exhaust_flash_depth[0] || raw->right_exhaust_flash_depth[0])
		return 1;
	return 0;
}

// FUNCTION: 0x4de030
DATABASE_TYRE *get_car_entity_powered_tyre_data(ENTITY *car_en)
{
	switch (CAR_DATABASE_DATA(car_en)->gearbox->drive_type)
	{
		case 1:
			return CAR_DATABASE_DATA(car_en)->front_tyre;
		case 2:
		case 3:
		default:
			return CAR_DATABASE_DATA(car_en)->back_tyre;
	}
}

// FUNCTION: 0x4de070
void update_session_car_translucencies(void)
{
	if (get_session_entity())
	{
		ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(),
			LIST_TYPE_SESSION_CAR);

		while (car_en)
		{
			update_car_translucency(car_en);
			car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
		}
	}
}

// FUNCTION: 0x4de0d0
void update_car_translucency(ENTITY *car_en)
{
	int player;

	for (player = 0; player <= PLAYER_TWO; player++)
	{
		float translucency = MIN(1.0f, CAR_DATA(car_en)->translucency);

		translucency = MIN(translucency, CAR_DATA(car_en)->mounting_translucency[player]);
		translucency = MIN(translucency, CAR_DATA(car_en)->network_translucency[player]);
		set_application_car_object_translucency_value(car_en, player, CLAMP(translucency, 0.0f, 1.0f));
		CAR_DATA(car_en)->network_translucency[player] = 1.0f;
	}
}

/* In a network race, the cars near the player's fade. */
// FUNCTION: 0x4de1b0
void fade_network_cars(void)
{
	void *session = get_network_race_session();

	if (session && !get_network_session_criteria(session, 3))
	{
		VECTOR *position = &CAR_DATA(((SESSION_ENTITY *)get_session_entity()->data)->player_cars[0])->viewpoint.position;
		ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(),
			LIST_TYPE_SESSION_CAR);

		while (car_en)
		{
			if (CAR_DATA(car_en)->control_type == CAR_CONTROL_TYPE_3)
			{
				float translucency = vector_xyz_sqr_range(position, &CAR_DATA(car_en)->viewpoint.position) * (1.0 / 16.0);

				CAR_DATA(car_en)->network_translucency[0] = CLAMP(translucency, 0.2f, 1.0f);
			}
			car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
		}
	}
}
