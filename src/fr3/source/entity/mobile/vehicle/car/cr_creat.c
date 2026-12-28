/* \fr3\source\entity\mobile\vehicle\car\cr_creat.c: creating the cars of a race, and what the machines of a network race
   send each other about them. Names from FR2 where it has the function, the others are ours. */

#include <math.h>
#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <gameflow.h>
#include <gametype.h>
#include <obj3d.h>
#include <matrix.h>
#include <db_track.h>
#include "../../../../database/db_car.h"

#define GAME_POOL_CAR 0x21
#define NUMBER_OF_WHEELS 4
#define NUMBER_OF_EXHAUSTS 4
#define MAX_EXHAUST_PARTICLES 5
#define TERRAIN_TYPE_OFFROAD 1
#define TRACK_DATA() ((DATABASE_TRACK *)(get_gameflow_current_track_element() + 0x20))	/* the element of the track's list, its data follows */

enum CAR_CONTROL_TYPES
{
	CAR_CONTROL_TYPE_1 = 1,
	CAR_CONTROL_TYPE_2,
	CAR_CONTROL_TYPE_3,
	CAR_CONTROL_TYPE_4,
	CAR_CONTROL_TYPE_PLAYER,
	CAR_CONTROL_TYPE_6
};

typedef struct
{
	unsigned int valid : 1;
	unsigned int index : 31;
} PARTICLE_TYPE;

/* A 3D object in the world; known members only. */
typedef struct
{
	int unknown_0;
	object_3d_id_number scene_id;
	int unknown_8[2];
	VIEWPOINT vp;
} INSTANCE_3D;

/* known members only */
typedef struct
{
	char data_0[0x4e0];
	VECTOR angular_momentum;
	char data_4f0[0x130];
	VECTOR momentum;
} CAR_MODEL_BODY;

typedef struct
{
	char data_0[0x2c];
	CAR_MODEL_BODY *body;
} CAR_MODEL;

typedef struct
{
	CAR_MODEL *model;
	char data_4[0x9];
	unsigned char brake;
	unsigned char throttle;
	char data_f[0x2];
	unsigned char data_11;
	char data_12;
	unsigned char steering;
	char data_14[0x78];
	float rpm;
} CAR_NETWORK_CONTROL;

typedef struct
{
	char data_0[0xb0];
	float magic_grip_number;
} WHEEL_TYRE;

typedef struct
{
	char data_0[0x100];
	WHEEL_TYRE *tyre;
	char data_104[0x8];
} CAR_WHEEL;

typedef struct
{
	char data_0[0x9c];
	CAR_WHEEL *wheels;
} CAR_WHEELS;

/* The controls of a car driven on another machine. */
typedef struct
{
	int data_0;
	int data_4;
	float latest[3];						/* throttle, steering, brake */
	float previous[3];
} NETWORK_CONTROL;

/* What a car's machine sends to the others. */
typedef struct
{
	unsigned int rotation;
	unsigned int velocity;
	unsigned int momentum;
	unsigned int angular_momentum;
	unsigned short velocity_magnitude;
	unsigned short momentum_magnitude;
	unsigned short angular_momentum_magnitude;
	unsigned short rpm;
	float x;
	float y;
	float z;
	float total_interpolant;
	unsigned char throttle;
	unsigned char brake;
	unsigned char gear;
	unsigned char steering;
} CAR_NETWORK_DATA;

typedef struct NETWORK_VARIABLE_STRUCT
{
	CAR_NETWORK_DATA *data;
	void (*pack)(struct NETWORK_VARIABLE_STRUCT *variable);
	void (*update)(struct NETWORK_VARIABLE_STRUCT *variable);
	int copy_received;
	CAR_NETWORK_DATA *previous;
	CAR_NETWORK_DATA *latest;
	int size;
	float previous_time;
	float time;
	int update_type;
	ENTITY *id;
} NETWORK_VARIABLE;

typedef struct
{
	char data_0[0x48];
	float length;
} TRACK_LENGTH_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

extern NETWORK_VARIABLE *add_network_variable(int machine_id, ENTITY *id, void *data, int size, int copy_received);
extern void set_network_variable_pack_function(NETWORK_VARIABLE *variable, void (*pack)(NETWORK_VARIABLE *variable));
extern void set_network_variable_update_function(NETWORK_VARIABLE *variable, void (*update)(NETWORK_VARIABLE *variable), int type);
extern int get_network_connection_type(void);
extern void create_car_sounds(ENTITY *car_en);
extern void animate_car_object(ENTITY *car_en, float time);
extern void create_ghost_entity(ENTITY *car_en, object_3d_id_number database_id);
extern void initialise_boost_desire(ENTITY *car_en);
extern void set_physics_input_data(ENTITY *car_en, int position);
extern struct CAR_CONTROL_STRUCT *create_car_model(ENTITY *car_en, void *physics_object);
extern void *create_rigid_body(char *name, ENTITY *en, int type, int index, object_3d_id_number id, int a, object_3d_id_number database_id);
extern void integrate_car_model(void *control, VECTOR *position, VECTOR *velocity, VECTOR *momentum, VECTOR *angular_momentum,
	VIEWPOINT *rotation, float time);
extern void initialise_car_entity(ENTITY *en);
extern void problem_log_printf(const char *format, ...);
extern object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number id, char *name);
extern unsigned char get_object_3d_scene_references_livery_id(object_3d_id_number id, object_3d_id_number livery_id);
extern void set_object_3d_livery_id(INSTANCE_3D *instance, object_3d_id_number livery_id);
extern INSTANCE_3D *construct_3d_object(MEMORY_POOL pool, object_3d_id_number id);
extern void set_object_3d_texture_cache_information(MEMORY_POOL pool, INSTANCE_3D *instance);
extern object_3d_id_number get_object_3d_locator_id_from_name(object_3d_id_number id, char *name);
extern int get_object_3d_locators_in_scene(void *objects, int size, object_3d_id_number scene_id, object_3d_id_number id);
extern void set_sub_object_visibility(object_3d_id_number database_id, INSTANCE_3D *instance, char *name, int visible);
extern void init_wheel_and_hub_sub_objects(object_3d_id_number database_id, int wheel, INSTANCE_3D *instance, void *data);
extern void *init_sub_object(object_3d_id_number database_id, INSTANCE_3D *instance, char *name, unsigned char *number, int visible);
extern struct CAR_LIGHT_STRUCT *init_light_flare_list(INSTANCE_3D *instance, char *name);
extern PARTICLE_TYPE get_particle_effect_type(char *name);
extern void *create_particle_emitter(char *name, int number_of_types);
extern void *add_particle_emitter_type(void *emitter, PARTICLE_TYPE type);
extern float normalise_interpolant(float interpolant);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_position_on_racing_line_from_param(float interpolant, int vertex, VECTOR *position);
extern float get_racing_line_offset_from_interpolant(float interpolant, int vertex);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern unsigned int pack_vector_direction(VECTOR vector);
extern unsigned short pack_vector_magnitude(VECTOR vector, float minimum, float maximum);
extern VECTOR unpack_vector(unsigned int direction, unsigned short magnitude, float minimum, float maximum);
extern void convert_matrix_to_quaternion(VECTOR *rotation, VIEWPOINT *viewpoint);

void initialise_car_tyre_grip(ENTITY *car_en);
void initialise_car_features(ENTITY *car_en, int livery);
void initialise_car_position(ENTITY *car_en, float total_interpolant, float offset);
void initialise_car_physics(ENTITY *car_en, int position);
void initialise_car_control(ENTITY *car_en, int player_index, int control_type);
void initialise_car_network_variable(ENTITY *car_en, int control_type);
void pack_car_network_data(NETWORK_VARIABLE *variable);
void update_car_network_data(NETWORK_VARIABLE *variable);

// FUNCTION: 0x4de2a0
ENTITY *create_car_entity(ENTITY *driver_en, DATABASE_CAR *car_data, int livery, int control_type, float total_interpolant, float offset,
	int position, int machine_id)
{
	CAR_ENTITY *raw;
	ENTITY *car_en = create_entity(ENTITY_TYPE_CAR, ENTITY_ATTR_PARENT, LIST_TYPE_CAR, driver_en, ENTITY_ATTR_END);

	((CAR_ENTITY *)car_en->data)->machine_id = machine_id;
	((CAR_ENTITY *)car_en->data)->car_data = (CAR_DATA_208 *)car_data;
	initialise_car_features(car_en, livery);
	initialise_car_position(car_en, total_interpolant, offset);
	initialise_car_control(car_en, ((DRIVER_ENTITY *)driver_en->data)->player_index, control_type);
	initialise_car_physics(car_en, position);
	initialise_car_tyre_grip(car_en);
	raw = car_en->data;
	if (raw->control_type == CAR_CONTROL_TYPE_PLAYER && get_gameflow_gameplay_type() == 11)
		create_ghost_entity(car_en, *(int *)&car_data->body->database_id);
	create_car_sounds(car_en);
	animate_car_object(car_en, 0.0f);
	initialise_car_network_variable(car_en, control_type);
	((CAR_ENTITY *)car_en->data)->player_translucency[0] = 1.0f;
	((CAR_ENTITY *)car_en->data)->player_translucency[1] = 1.0f;
	((CAR_ENTITY *)car_en->data)->mounting_translucency[0] = 1.0f;
	((CAR_ENTITY *)car_en->data)->mounting_translucency[1] = 1.0f;
	((CAR_ENTITY *)car_en->data)->network_translucency[0] = 1.0f;
	((CAR_ENTITY *)car_en->data)->network_translucency[1] = 1.0f;
	return car_en;
}

// FUNCTION: 0x4de3c0
ENTITY *create_car_entity_fn(int type, void *data)
{
	ENTITY *en = get_free_entity(type);

	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_CAR), sizeof(CAR_ENTITY), 0);
		memset(en->data, 0, sizeof(CAR_ENTITY));
		set_entity_attributes(en, data);
		initialise_car_entity(en);
	}
	return en;
}

// FUNCTION: 0x4de420
void overload_car_create_functions(void)
{
	fn_create_entity[ENTITY_TYPE_CAR] = create_car_entity_fn;
}

// FUNCTION: 0x4de430
void set_car_livery(ENTITY *car_en, int livery)
{
	DATABASE_BODY *body = ((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->body;
	object_3d_id_number id = get_object_3d_id_from_name(*(int *)&body->database_id, body->object_3d_shape_name);
	object_3d_id_number livery_id = get_object_3d_livery_id_from_name(*(int *)&body->database_id, car_livery_type_names[livery]);

	if (get_object_3d_scene_references_livery_id(id, livery_id))
		set_object_3d_livery_id(((CAR_ENTITY *)car_en->data)->instance, livery_id);
	else
		problem_log_printf("No livery %s for %s", car_livery_type_names[livery], ((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->name);
}

/* The parts of the model that are shown and hidden, the lights and the particles of the exhausts. */
// FUNCTION: 0x4de4b0
void initialise_car_model_parts(ENTITY *car_en, object_3d_id_number database_id)
{
	DATABASE_TRACK *track_data;
	int flare;
	PARTICLE_TYPE type;
	object_3d_id_number id;
	int loop;
	CAR_ENTITY *raw = car_en->data;
	INSTANCE_3D *instance = raw->instance;

	track_data = TRACK_DATA();
	set_sub_object_visibility(database_id, instance, "HEADLIGHTS_ON", track_data->car_headlights_required);
	set_sub_object_visibility(database_id, instance, "HEADLIGHTS_OFF", !track_data->car_headlights_required);
	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
		init_wheel_and_hub_sub_objects(database_id, loop, instance, &raw->wheel_objects[loop]);
	raw->spoilers = init_sub_object(database_id, instance, "SPOILER", &raw->spoiler_depth, 1);
	raw->brake_lights_on_list = init_sub_object(database_id, instance, "BRAKE_LIGHTS_ON", &raw->brake_lights_on_depth, 0);
	raw->brake_lights_off_list = init_sub_object(database_id, instance, "BRAKE_LIGHTS_OFF", &raw->brake_lights_off_depth, 1);
	raw->reverse_lights_on_list = init_sub_object(database_id, instance, "REVERSE_LIGHTS_ON", &raw->reverse_lights_on_depth, 0);
	raw->reverse_lights_off_list = init_sub_object(database_id, instance, "REVERSE_LIGHTS_OFF", &raw->reverse_lights_off_depth, 1);
	for (loop = 0; loop < NUMBER_OF_EXHAUSTS; loop++)
	{
		char name[32];

		safe_sprintf(name, sizeof(name), "LEFT_EXHAUST_%d", loop + 1);
		raw->left_exhaust_flash[loop] = init_sub_object(database_id, instance, name, &raw->left_exhaust_flash_depth[loop], 0);
		safe_sprintf(name, sizeof(name), "RIGHT_EXHAUST_%d", loop + 1);
		raw->right_exhaust_flash[loop] = init_sub_object(database_id, instance, name, &raw->right_exhaust_flash_depth[loop], 0);
	}
	raw->boost_particle_emitter = create_particle_emitter("Boost Emitter", 2);
	id = get_object_3d_locator_id_from_name(instance->scene_id, "EXHAUST");
	if (OBJECT_3D_ID_VALID(id))
	{
		raw->number_of_flares = get_object_3d_locators_in_scene(raw->exhausts, MAX_EXHAUST_PARTICLES, instance->scene_id, id);
		raw->exhaust_particle_emitter = create_particle_emitter("Exhaust Emitter", raw->number_of_flares);
		for (flare = 0; flare < raw->number_of_flares; flare++)
		{
			type = get_particle_effect_type("EXHAUST");
			if (!type.valid)
			{
#line 465 "\fr3\source\entity\mobile\vehicle\car\cr_creat.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Couldn't find particle effect");
			}
			raw->flares[flare] = add_particle_emitter_type(raw->exhaust_particle_emitter, type);
		}
	}
	type = get_particle_effect_type("BOOST");
	if (!type.valid)
	{
#line 480 "\fr3\source\entity\mobile\vehicle\car\cr_creat.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Couldn't find particle effect");
	}
	raw->left_boost_emitter = add_particle_emitter_type(raw->boost_particle_emitter, type);
	raw->right_boost_emitter = add_particle_emitter_type(raw->boost_particle_emitter, type);
	raw->headlights = init_light_flare_list(instance, "HEADLIGHTS");
	raw->rear_lights = init_light_flare_list(instance, "REARLIGHTS");
	raw->brake_lights = init_light_flare_list(instance, "BRAKELIGHTS");
}

/* How far the performance of the other cars is from the average of the players'. */
// FUNCTION: 0x4de830
void calculate_player_cars_average_performance(void)
{
	float number_of_players = 0.0f;
	float performance = 0.0f;
	ENTITY *car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR);

	while (car_en)
	{
		if (((CAR_ENTITY *)car_en->data)->control_type == CAR_CONTROL_TYPE_PLAYER || ((CAR_ENTITY *)car_en->data)->control_type == CAR_CONTROL_TYPE_6)
		{
			DATABASE_CAR *car_data = (DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data;

			number_of_players += 1.0f;
			performance += car_data->performance[4];
		}
		car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR);
	}
	if (number_of_players > 0.0f)
	{
		performance /= number_of_players;
		for (car_en = fn_get_entity_first_child[get_session_entity()->type][LIST_TYPE_SESSION_CAR](get_session_entity(), LIST_TYPE_SESSION_CAR); car_en; car_en = fn_get_entity_child_succ[car_en->type][LIST_TYPE_SESSION_CAR](car_en, LIST_TYPE_SESSION_CAR))
		{
			if (((CAR_ENTITY *)car_en->data)->control_type == CAR_CONTROL_TYPE_1 || ((CAR_ENTITY *)car_en->data)->control_type == CAR_CONTROL_TYPE_2)
				((CAR_ENTITY *)car_en->data)->catchup_biasing = (performance - ((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->performance[4]) * 100.0f;
		}
	}
}

// FUNCTION: 0x4de950
void initialise_car_tyre_grip(ENTITY *car_en)
{
	int loop;
	CAR_WHEELS *physics = (CAR_WHEELS *)((CAR_ENTITY *)car_en->data)->physics;
	unsigned int terrain_type = TRACK_DATA()->terrain_type;

	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
	{
		int axle = loop < 2 ? 1 : 2;
		DATABASE_TYRE *tyre = (&((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->front_tyre)[axle - 1];

		if (terrain_type < 2 && terrain_type == TERRAIN_TYPE_OFFROAD)
			physics->wheels[loop].tyre->magic_grip_number = tyre->offroad_magic_grip_number;
		else
			physics->wheels[loop].tyre->magic_grip_number = tyre->road_magic_grip_number;
	}
}

// FUNCTION: 0x4de9f0
void initialise_car_features(ENTITY *car_en, int livery)
{
	DATABASE_BODY *body;
	object_3d_id_number id;
	CAR_ENTITY *raw = car_en->data;

	set_4d_identity_matrix(&raw->viewpoint);
	body = ((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->body;
	id = get_object_3d_id_from_name(*(int *)&body->database_id, body->object_3d_shape_name);
	if (OBJECT_3D_ID_VALID(id))
	{
		raw->instance = construct_3d_object(get_game_memory_pool(GAME_POOL_CAR), id);
		set_car_livery(car_en, livery);
		set_object_3d_texture_cache_information(get_game_memory_pool(GAME_POOL_CAR), raw->instance);
	}
	else
	{
#line 697 "\fr3\source\entity\mobile\vehicle\car\cr_creat.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to construct car: %s", body->object_3d_shape_name);
	}
	((CAR_ENTITY *)car_en->data)->object_id = id;
	initialise_car_model_parts(car_en, *(int *)&body->database_id);
}

/* Puts the car on the track, facing along it. */
// FUNCTION: 0x4deae0
void initialise_car_position(ENTITY *car_en, float total_interpolant, float offset)
{
	int current_vertex;
	float additional_offset;
	VECTOR position2;
	float racing_line_offset;
	VECTOR direction;
	float look_ahead_distance;
	VIEWPOINT attitude;
	VECTOR position1;
	float ahead_interpolant;
	float interpolant;

	((CAR_ENTITY *)car_en->data)->total_interpolant = total_interpolant;
	((CAR_ENTITY *)car_en->data)->previous_total_interpolant = total_interpolant;
	interpolant = normalise_interpolant(total_interpolant);
	((CAR_ENTITY *)car_en->data)->interpolant = interpolant;
	((CAR_ENTITY *)car_en->data)->previous_interpolant = interpolant;
	current_vertex = calc_current_vertex(interpolant, 0);
	((CAR_ENTITY *)car_en->data)->current_vertex = current_vertex;
	racing_line_offset = get_racing_line_offset_from_interpolant(interpolant, current_vertex);
	((CAR_ENTITY *)car_en->data)->racing_line_offset = racing_line_offset;
	additional_offset = offset - racing_line_offset;
	((CAR_ENTITY *)car_en->data)->offset = additional_offset;
	get_position_on_racing_line_from_param(interpolant, current_vertex, &position1);
	look_ahead_distance = 15.0f / do_not_use_externd_ai_track->length;
	ahead_interpolant = interpolant + look_ahead_distance;
	ahead_interpolant = normalise_interpolant(ahead_interpolant);
	current_vertex = calc_current_vertex(ahead_interpolant, current_vertex);
	get_position_on_racing_line_from_param(ahead_interpolant, current_vertex, &position2);
	direction.x = position2.x - position1.x;
	direction.y = position2.y - position1.y;
	direction.z = position2.z - position1.z;
	direction.w = 0.0f;
	vector_xyz_safe_normalise_function(&direction, &direction);
	get_3d_matrix_from_unit_vector(&attitude, &direction);
	attitude.position.x = position1.x;
	attitude.position.y = position1.y;
	attitude.position.z = position1.z;
	attitude.position.w = position1.w;
	copy_matrix(&((CAR_ENTITY *)car_en->data)->viewpoint, &attitude);
}

// FUNCTION: 0x4dec10
void initialise_car_physics(ENTITY *car_en, int position)
{
	object_3d_id_number id;
	DATABASE_BODY *body;
	char name[32];

	body = ((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)->body;
	((CAR_ENTITY *)car_en->data)->physics_id = position;
	set_physics_input_data(car_en, position);
	id = ((CAR_ENTITY *)car_en->data)->object_id;
	switch (((CAR_ENTITY *)car_en->data)->control_type)
	{
		case CAR_CONTROL_TYPE_PLAYER:
			safe_sprintf(name, sizeof(name), "PLAYER Controlled Car");
			break;
		default:
			safe_sprintf(name, sizeof(name), "AI Controlled Car");
			break;
	}
	((CAR_ENTITY *)car_en->data)->car_model = create_car_model(car_en, create_rigid_body(name, car_en, 5, position, id, 4, *(int *)&body->database_id));
}

// FUNCTION: 0x4decc0
void initialise_car_control(ENTITY *car_en, int player_index, int control_type)
{
	ENTITY *session_en = get_session_entity();

	switch (control_type)
	{
		case CAR_CONTROL_TYPE_1:
		case CAR_CONTROL_TYPE_2:
		case CAR_CONTROL_TYPE_3:
		case CAR_CONTROL_TYPE_4:
		case CAR_CONTROL_TYPE_6:
			break;
		case CAR_CONTROL_TYPE_PLAYER:
			((SESSION_ENTITY *)session_en->data)->player_cars[player_index] = car_en;
			break;
		default:
#line 911 "\fr3\source\entity\mobile\vehicle\car\cr_creat.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown CAR_CONTROL_TYPE");
			break;
	}
	initialise_boost_desire(car_en);
	((CAR_ENTITY *)car_en->data)->control_type = control_type;
	((CAR_ENTITY *)car_en->data)->accelerator_input = 0;
	((CAR_ENTITY *)car_en->data)->number_of_laps = 1;
	((CAR_ENTITY *)car_en->data)->maximum_deceleration = 5.0f;
	((CAR_ENTITY *)car_en->data)->brake_input = 0.0f;
	((CAR_ENTITY *)car_en->data)->max_speed = 100.0f;
	((CAR_ENTITY *)car_en->data)->speed = 0.0f;
}

// FUNCTION: 0x4ded70
void initialise_car_network_variable(ENTITY *car_en, int control_type)
{
	CAR_ENTITY *raw = car_en->data;

	if (get_network_connection_type())
	{
		NETWORK_VARIABLE *variable = add_network_variable(((CAR_ENTITY *)car_en->data)->machine_id, car_en, raw->network_data,
			sizeof(CAR_NETWORK_DATA), 0);

		if (variable)
		{
			set_network_variable_update_function(variable, update_car_network_data, 3);
			set_network_variable_pack_function(variable, pack_car_network_data);
		}
	}
}

// FUNCTION: 0x4dedd0
void pack_car_network_data(NETWORK_VARIABLE *variable)
{
	VECTOR *momentum;
	VECTOR *vector;
	VECTOR position;
	VECTOR *angular_momentum;
	ENTITY *car_en = variable->id;
	CAR_NETWORK_CONTROL *control = (CAR_NETWORK_CONTROL *)((CAR_ENTITY *)car_en->data)->car_model;
	float total_interpolant = ((CAR_ENTITY *)car_en->data)->total_interpolant;
	CAR_NETWORK_DATA *data = variable->data;

	data->rotation = pack_matrix_rotation(&((CAR_ENTITY *)car_en->data)->viewpoint);
	position = ((CAR_ENTITY *)car_en->data)->viewpoint.position;
	data->x = position.x;
	data->y = position.y;
	data->z = position.z;
	vector = &((CAR_ENTITY *)car_en->data)->velocity;
	data->velocity = pack_vector_direction(*vector);
	data->velocity_magnitude = pack_vector_magnitude(*vector, 0.0f, 112.0f);
	momentum = &control->model->body->momentum;
	data->momentum = pack_vector_direction(*momentum);
	data->momentum_magnitude = pack_vector_magnitude(*momentum, 0.0f, 80.0f);
	angular_momentum = &control->model->body->angular_momentum;
	data->angular_momentum = pack_vector_direction(*angular_momentum);
	data->angular_momentum_magnitude = pack_vector_magnitude(*angular_momentum, 0.0f, 20000.0f);
	data->total_interpolant = total_interpolant;
	data->rpm = (int)control->rpm;
	data->throttle = control->throttle;
	data->steering = control->steering;
	data->brake = control->brake;
	data->gear = control->data_11;
}

// FUNCTION: 0x4def20
void update_car_network_data(NETWORK_VARIABLE *variable)
{
	ENTITY *car_en = variable->id;
	CAR_ENTITY *raw = car_en->data;
	CAR_NETWORK_DATA *previous = variable->previous;
	CAR_NETWORK_DATA *latest = variable->latest;
	float time = variable->time;
	float previous_time = variable->previous_time;
	NETWORK_CONTROL *network_control = (NETWORK_CONTROL *)raw->network_control;
	unsigned char data_2a = latest->gear;
	float time_length;
	float rpm = (float)(int)latest->rpm;
	float interpolant;
	VIEWPOINT rotation;
	VECTOR position;
	VECTOR velocity;
	VECTOR momentum;
	VECTOR angular_momentum;
	float total_interpolant = latest->total_interpolant;
	CAR_NETWORK_CONTROL *control;
	INSTANCE_3D *instance;

	raw->total_interpolant = total_interpolant;
	interpolant = normalise_interpolant(total_interpolant);
	((CAR_ENTITY *)car_en->data)->interpolant = interpolant;
	unpack_matrix_rotation(&rotation, latest->rotation);
	position.x = 0.0f;
	position.y = 0.0f;
	position.z = 0.0f;
	position.w = 0.0f;
	position.x = latest->x;
	position.y = latest->y;
	position.z = latest->z;
	velocity = unpack_vector(latest->velocity, latest->velocity_magnitude, 0.0f, 112.0f);
	momentum = unpack_vector(latest->momentum, latest->momentum_magnitude, 0.0f, 80.0f);
	angular_momentum = unpack_vector(latest->angular_momentum, latest->angular_momentum_magnitude, 0.0f, 20000.0f);
	network_control->latest[0] = latest->throttle / 255.0f;
	network_control->latest[1] = latest->steering / 127.0f;
	network_control->latest[2] = latest->brake / 255.0f;
	network_control->previous[0] = previous->throttle / 255.0f;
	network_control->previous[1] = previous->steering / 255.0f;
	network_control->previous[2] = previous->brake / 255.0f;
	control = (CAR_NETWORK_CONTROL *)((CAR_ENTITY *)car_en->data)->car_model;
	instance = ((CAR_ENTITY *)car_en->data)->instance;
	convert_matrix_to_quaternion(&raw->network_start_rotation, &instance->vp);
	convert_matrix_to_quaternion(&raw->network_rotation, &rotation);
	raw->network_time = 0.0f;
	raw->network_position_error.x = instance->vp.position.x - position.x;
	raw->network_position_error.y = instance->vp.position.y - position.y;
	raw->network_position_error.z = instance->vp.position.z - position.z;
	raw->network_position_error.w = instance->vp.position.w - position.w;
	raw->network_position_correction.x = raw->network_position_error.x;
	raw->network_position_correction.y = raw->network_position_error.y;
	raw->network_position_correction.z = raw->network_position_error.z;
	raw->network_position_correction.w = raw->network_position_error.w;
	time_length = time - previous_time;
	raw->network_time_length = time_length;
	raw->network_silence_time = 0;
	integrate_car_model(control, &position, &velocity, &momentum, &angular_momentum, &rotation, 0.0f);
	control->data_11 = data_2a;
	control->rpm = rpm;
}
