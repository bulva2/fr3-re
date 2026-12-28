/* \fr3\source\physics\physics.c: the rigid body system: the cars and the cubes obstacles borrow while they are knocked about. Works out the
   forces on every body, integrates them and calculates the grip of the tyres. Original range 0x4f9e30-0x501a94. Function names are FR2's or
   TIR's where they have them. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <files.h>
#include <safestr.h>
#include <safemem.h>
#include <gamepool.h>
#include <linklist.h>
#include <vector.h>
#include <matrix.h>
#include <entity.h>
#include <ent_data.h>
#include <obj3d.h>
#include <game.h>
#include <physics.h>
#include "../database/database.h"
#include "../database/car_parts.h"
#include "../database/db_car.h"
#include "../database/surface.h"

#define PHYSICS_POOL 0x3e
#define LOG_FILENAME "logfile\\physics.log"
#define PI 3.14159265359f
#define TWO_PI 6.2831853f
#define RAD(x) ((x) * (PI / 180.0f))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MAX_FLOAT 3.402823466e+38f

#define NUMBER_OF_PLAYERS 2
#define NUMBER_OF_LONGITUDINAL_ROWS 10
#define NUMBER_OF_LATERAL_ROWS 11
#define NUMBER_OF_VERTICAL_LOADS 9
#define RACE_STATE_TYPE_READY 2
#define RACE_STATE_TYPE_WAITING_TO_START 6
#define CONTROL_TYPE_AI 1
#define CONTROL_TYPE_PLAYER 5
#define POINT_MASS_TYPE_FUEL 1

/* index into the setup's and the tyre pairs: 1 front, 2 rear */
#define AXEL_TYPE(wheel) ((wheel) < 2 ? 1 : 2)
#define SETUP(pair, axel) (((float *)&(pair))[axel])
#define CAR_TYRES(car) ((DATABASE_TYRE **)&(car)->unknown)

#define VECTOR_SET(v, a, b, c, d) ((v).x = (a), (v).y = (b), (v).z = (c), (v).w = (d))
#define VECTOR_COPY(v, a) ((v).x = (a).x, (v).y = (a).y, (v).z = (a).z, (v).w = (a).w)
#define VECTOR_ADD(v, a, b) ((v).x = (a).x + (b).x, (v).y = (a).y + (b).y, (v).z = (a).z + (b).z, (v).w = (a).w + (b).w)
#define VECTOR_SUBTRACT(v, a, b) ((v).x = (a).x - (b).x, (v).y = (a).y - (b).y, (v).z = (a).z - (b).z, (v).w = (a).w - (b).w)
#define VECTOR_SCALE(v, a, s) ((v).x = (a).x * (s), (v).y = (a).y * (s), (v).z = (a).z * (s), (v).w = (a).w * (s))
#define VECTOR_SCALE_ADD(v, a, s, b) ((v).x = (a).x * (s) + (b).x, (v).y = (a).y * (s) + (b).y, (v).z = (a).z * (s) + (b).z, (v).w = (a).w * (s) + (b).w)
#define VECTOR_MULTIPLY(v, a, b) ((v).x = (a).x * (b).x, (v).y = (a).y * (b).y, (v).z = (a).z * (b).z, (v).w = (a).w * (b).w)
#define VECTOR_ADD_SCALED(v, a, s) ((v).x += (a).x * (s), (v).y += (a).y * (s), (v).z += (a).z * (s), (v).w += (a).w * (s))

/* known members only */
typedef struct
{
	void *parent;
	char *sub_objects;
	int data_8;
	int data_c;
	VECTOR position;
} OBJECT_3D_SUB_INSTANCE;

typedef struct INSTANCE_3D_STRUCT INSTANCE_3D;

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

typedef struct
{
	float x_min;
	float x_max;
	float y_min;
	float y_max;
	float z_min;
	float z_max;
} OBJECT_3D_BOUNDS;

/* see db_mat.c */
typedef struct DATABASE_MATERIAL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	char sparkable;
	char moveable;
	float mass_scaling_factor;
} DATABASE_MATERIAL;

/* what CAR_ENTITY.data_c0 points to, see model.c; known members only */
typedef struct
{
	char data_0[0x74];
	float nitro;
	char data_78[0x85];
	unsigned char slide : 1;
} CAR_MODEL;

extern char *car_hub_names[];
extern float track_wetness_scale;
extern float number_of_terrain_checks;						/* phy_coll.c: the time its last step took, ... */
extern float maximum_number_of_terrain_checks;						/* the longest so far, */
extern float average_number_of_terrain_checks;						/* the average */
extern float number_of_terrain_check_frames;						/* and the number of steps */
extern OBJECT_3D_BOUNDS *get_object_3d_collision_bounds(object_3d_id_number id);
extern object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number id, char *name);
extern int validate_object_3d_id_number(object_3d_id_number id);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern INSTANCE_3D *construct_game_3d_object(int pool, object_3d_id_number id);	/* get an instance of an object ... */
extern void destruct_game_3d_object(int pool, INSTANCE_3D *instance);	/* and give it back */
extern void *create_3d_ground_elevation_cache(MEMORY_POOL pool);
extern void destroy_3d_ground_elevation_cache(MEMORY_POOL pool, void *terrain_cache);
extern unsigned int get_3d_ground_last_elevation_system_texture(void *terrain_cache);
extern void get_3d_ground_elevation(VECTOR position, int unused, float *height, VECTOR *normal, void *terrain_cache);
extern void get_3d_transformation_matrix_from_face_normal_and_heading_function(VIEWPOINT *result, VECTOR *normal, float heading);
extern void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void orthonormalize_3d_matrix(VIEWPOINT *attitude);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void vector_xyzw_interpolate_function(VECTOR *result, VECTOR *v1, VECTOR *v2, float interpolant);
extern LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr);
extern DATABASE_MATERIAL *get_database_material_data(char *name);
extern PHYSICS_POINT_MASS *get_database_body_point_mass_list(DATABASE_BODY *body);
extern COLLISION_SPHERE *get_database_body_collision_sphere_list(DATABASE_BODY *body);
extern LATERAL_ROW *get_tyre_lateral_combined_values(DATABASE_TYRE *tyre);
extern SURFACE_STRUCT *get_current_track_surface_info_data(void);
extern void set_game_delta_time(float time);
extern int get_gameflow_race_state(void);					/* the race's state */
extern LINKED_LIST_ELEMENT *get_gameflow_current_track_element(void);	/* the race's track */
extern void update_car_model(int iteration);
extern void add_joystick_force(int controller, float force);
extern void memory_stub_2(int controller);
extern void initialise_physics_constraints(void);
/* phy_coll.c */
extern void initialise_physics_collision_system(void);
extern void collision_check_with_ground(RIGID_BODY *rb, float time);
extern void pre_check_cube_with_ground(RIGID_BODY *rb, float time);
extern void pre_check_vehicle_with_ground(RIGID_BODY *rb, float time);
extern void collision_check_rigid_body_rigid_body(RIGID_BODY *rb, LINKED_LIST *rigid_body_list, LINKED_LIST_ELEMENT *list_element, float time);
extern void collision_check_rigid_body_wall(RIGID_BODY *rb, float time);
extern void start_car_vibration(RIGID_BODY *rb);

void clear_physics_input_data(int physics_id, int full_clear);
void update_gameplay_physics_modifications(RIGID_BODY *rb);
void apply_forces(RIGID_BODY *rb);
void resolve_forces(RIGID_BODY *rb, int target_index, int source_index);
void euler_integrator(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time);
void euler_integrator_simple(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time);
void integrate_springs(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time);
void integrate_quantities(RIGID_BODY *rb, float delta_time);
void integrate_quantities_simple(RIGID_BODY *rb, float delta_time);
void calculate_inverse_world_inertia_tensor(RIGID_BODY *rb, int target_index, int initial_index, VIEWPOINT *attitude);
void calculate_spring_forces(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time);
float calculate_tyre_friction_max(RIGID_BODY *rb, COLLISION_POINT *collision_point, float mass);
float get_longitudinal_combined_value(float slip_ratio, float slip_angle, DATABASE_TYRE *tyre_data);
float get_lateral_combined_value(float slip_ratio, float slip_angle, DATABASE_TYRE *tyre_data);
void update_rigid_body_list_index(RIGID_BODY *rb, LINKED_LIST_ELEMENT *list_element);
void verify_rigid_bodies(void);

char *gameplay_modification_type_names[] =
{
	"INVALID",
	"ANTI_LOCK_BRAKES",
	"INCREASE_DAMPING",
	"INCREASE_LOW_SPEED_GRIP",
	"RETURN_TO_CENTRE_LINE",
	"SLIDE_CORRECTION",
	"TRACTION_CONTROL",
	"NUM_GAMEPLAY_MODIFICATION_TYPES"
};
char *physics_system_state_names[] =
{
	"PHYSICS_SYSTEM_STATE_INVALID",
	"PHYSICS_SYSTEM_STATE_DEINITIALISED",
	"PHYSICS_SYSTEM_STATE_DEINITIALISING",
	"PHYSICS_SYSTEM_STATE_INITIALISED",
	"PHYSICS_SYSTEM_STATE_INITIALISING",
	"PHYSICS_SYSTEM_STATE_PRE_ITERATING",
	"PHYSICS_SYSTEM_STATE_RUNNING",
	"PHYSICS_SYSTEM_STATE_UNINITIALISED"
};
LINKED_LIST *inactive_rigid_body_list = NULL;
int rigid_body_active_count = 0;				/* never used */
int rigid_body_created_count = 0;
int rigid_body_count = 0;
int rigid_body_frame_count = 0;
int disable_all_physics_flag = 0;
int rigid_body_simulation_frequency = 50;
float physics_sea_speed = 3.0f;					/* how fast the water carries bodies along, and how quickly they reach that speed */
float physics_stream_speed = 18.0f;
float physics_stream_strength = 0.02f;
float physics_fast_stream_speed = 50.0f;
float physics_fast_stream_strength = 0.1f;
float one_over_physics_gravity = 0.0f;
float rigid_body_delta_time = 0.0f;
float rigid_body_slow_motion = 1.0f;
float one_over_rigid_body_delta_time = 0.0f;
float physics_inertia_tensor_multiplier = 1.0f;
float physics_friction_height = 0.9f;			/* where the tyres push the car: how far up to its centre of gravity, */
float physics_friction_height_speed = 70.0f;	/* and the speed at which it is reached */
float physics_gravity = 0.0f;
float physics_air_density = 1.0f;
float physics_max_damping_speed = 60.0f;
float physics_unused_friction = 0.65f;						/* never used */
float physics_max_slide_damping = 100.0f;
float physics_linear_damping = 1.0f;
float physics_friction_degrade_value = 0.0f;
float physics_spring_stop_tolerance = 0.035f;

VECTOR physics_vehicle_base_damping;
LINKED_LIST *rigid_body_list[NUMBER_OF_RIGID_BODY_LISTS];
PHYSICS_DATA car_states[MAX_RIGID_BODIES];		/* physics_input_data */
VECTOR physics_vehicle_max_damping;
VECTOR physics_vehicle_min_damping;
PHYSICS_SYSTEM_STATE physics_system_state;

/* The last step of the Runge-Kutta integration: the weighted average of the four slopes. */
// FUNCTION: 0x4f9e30
void integrate_value(float *result, float source1, float source2, float source3, float source4, float time)
{
	*result += ((source2 + source3) * 2.0f + source1 + source4) * time;
}

// FUNCTION: 0x4f9e50
void integrate_vector(VECTOR *result, VECTOR *source1, VECTOR *source2, VECTOR *source3, VECTOR *source4, float time)
{
	VECTOR total;
	VECTOR sum;
	VECTOR middle;

	VECTOR_ADD(middle, *source2, *source3);
	VECTOR_SCALE_ADD(sum, middle, 2.0f, *source1);
	VECTOR_ADD(total, sum, *source4);
	VECTOR_ADD_SCALED(*result, total, time);
	result->w = 0.0f;
}

// FUNCTION: 0x4f9f00
void initialise_rigid_body_system(void)
{
	char name[32];
	int loop;

	set_physics_system_state(PHYSICS_SYSTEM_STATE_INITIALISING);
	inactive_rigid_body_list = create_linked_list("Dead Rigid Bodies", sizeof(RIGID_BODY), destroy_rigid_body, 1, 0, 0, 0);
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		safe_sprintf(name, 32, "Active Rigid Body list %d", loop);
		rigid_body_list[loop] = create_linked_list(name, sizeof(RIGID_BODY), destroy_rigid_body, 1, 0, 0, 0);
	}
	for (loop = 0; loop < MAX_RIGID_BODIES; loop++)
		set_physics_input_data_flag(loop, 0);
	rigid_body_active_count = 0;
	rigid_body_created_count = 0;
	rigid_body_count = 0;
	set_rigid_body_frame_count(0);
	set_physics_gravity(12.753f);
	rigid_body_frame_count = 0;
	physics_air_density = 1.0f;
	set_rigid_body_delta_time(1.0f / rigid_body_simulation_frequency);
	initialise_physics_collision_system();
	initialise_physics_constraints();
	physics_vehicle_min_damping.x = 0.85f;
	physics_vehicle_min_damping.y = 1.5f;
	physics_vehicle_min_damping.z = 1.25f;
	physics_vehicle_min_damping.w = 0.0f;
	physics_vehicle_max_damping.x = 1.75f;
	physics_vehicle_max_damping.y = 3.1f;
	physics_vehicle_max_damping.z = 2.75f;
	physics_vehicle_max_damping.w = 0.0f;
	physics_vehicle_base_damping.x = 1.0f;
	physics_vehicle_base_damping.y = 1.0f;
	physics_vehicle_base_damping.z = 1.0f;
	physics_vehicle_base_damping.w = 0.0f;
	reset_log_file(LOG_FILENAME);
	set_physics_system_state(PHYSICS_SYSTEM_STATE_INITIALISED);
}

// FUNCTION: 0x4fa070
void deinitialise_rigid_body_system(void)
{
	int loop;

	set_physics_system_state(PHYSICS_SYSTEM_STATE_DEINITIALISING);
	destroy_linked_list(inactive_rigid_body_list);
	inactive_rigid_body_list = NULL;
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		destroy_linked_list(rigid_body_list[loop]);
		rigid_body_list[loop] = NULL;
	}
	set_physics_system_state(PHYSICS_SYSTEM_STATE_DEINITIALISED);
}

// FUNCTION: 0x4fa0c0
void enable_all_physics(void)
{
	set_disable_all_physics_flag(0);
}

// FUNCTION: 0x4fa0d0
void destroy_all_rigid_bodies(void)
{
	LINKED_LIST_ELEMENT *list_element;
	int loop;

	for (list_element = inactive_rigid_body_list->first_element; list_element; list_element = inactive_rigid_body_list->first_element)
		destroy_linked_list_element(list_element);
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = rigid_body_list[loop]->first_element)
			destroy_linked_list_element(list_element);
	}
}

/* Lets the cars settle on their wheels before a race, for three seconds. */
// FUNCTION: 0x4fa120
void pre_iterate_physics(void)
{
	float wheel_position[NUMBER_OF_WHEELS];
	float pre_iterations;
	int player_loop;
	int physics_loop;
	int wheel_loop;

	set_physics_system_state(PHYSICS_SYSTEM_STATE_PRE_ITERATING);
	set_game_delta_time(1.0f / 30.0f);
	set_rigid_body_delta_time(1.0f / rigid_body_simulation_frequency);
	for (pre_iterations = 3.0f / rigid_body_delta_time; pre_iterations > 0.0f; pre_iterations -= 1.0f)
	{
		update_physics_pre_stage(0);
		update_rigid_bodies(0, 0);
		update_car_model(0);
	}
	for (player_loop = 0; player_loop < NUMBER_OF_PLAYERS; player_loop++)
	{
		memory_stub_2(player_loop);
		add_joystick_force(player_loop, 0.0f);
	}
	for (physics_loop = 0; physics_loop < NUMBER_OF_CAR_BODIES; physics_loop++)
	{
		for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
			wheel_position[wheel_loop] = car_states[physics_loop].wheel_height[wheel_loop];
		clear_physics_input_data(physics_loop, 0);
		for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
			car_states[physics_loop].wheel_height[wheel_loop] = wheel_position[wheel_loop];
	}
	set_physics_system_state(PHYSICS_SYSTEM_STATE_RUNNING);
}

#define SIN_25_DEG 0.42261821f
#define COS_25_DEG 0.9063077f
#define SIN_70_DEG 0.9396926f
#define COS_70_DEG 0.34202009f

#define SET_POINT_POSITION(rb, point, depth, x, y, z) VECTOR_SET((rb)->collision_points[point].position[depth], x, y, z, 0.0f)

/* the same as separate statements */
#define SET_POINT_MEMBERS(rb, point, depth, x_position, y_position, z_position) \
	(rb)->collision_points[point].position[depth].x = (x_position); \
	(rb)->collision_points[point].position[depth].y = (y_position); \
	(rb)->collision_points[point].position[depth].z = (z_position); \
	(rb)->collision_points[point].position[depth].w = 0.0f

/* the corners of the body's box */
#define SET_BOX_POINTS(rb, depth) \
	SET_POINT_POSITION(rb, 0, depth, (rb)->x_min, (rb)->y_min, (rb)->z_max); \
	SET_POINT_POSITION(rb, 1, depth, (rb)->x_max, (rb)->y_min, (rb)->z_max); \
	SET_POINT_POSITION(rb, 2, depth, (rb)->x_min, (rb)->y_min, (rb)->z_min); \
	SET_POINT_POSITION(rb, 3, depth, (rb)->x_max, (rb)->y_min, (rb)->z_min); \
	SET_POINT_POSITION(rb, 4, depth, (rb)->x_min, (rb)->y_max, (rb)->z_max); \
	SET_POINT_POSITION(rb, 5, depth, (rb)->x_max, (rb)->y_max, (rb)->z_max); \
	SET_POINT_POSITION(rb, 6, depth, (rb)->x_min, (rb)->y_max, (rb)->z_min); \
	SET_POINT_POSITION(rb, 7, depth, (rb)->x_max, (rb)->y_max, (rb)->z_min)

// FUNCTION: 0x4fa250
RIGID_BODY *create_rigid_body(char *name, ENTITY *en, int type, int index, object_3d_id_number object_id, int inertial_mass_type,
	object_3d_id_number new_object_3d_id)
{
	PHYSICS_DATA *physics_data;
	RIGID_BODY *new_rb;
	DATABASE_MATERIAL *material_data;
	int body_loop;
	LINKED_LIST_ELEMENT *new_element;

	material_data = NULL;
	physics_data = PHYSICS_DATA_PTR(index);
	rigid_body_count++;
	new_element = create_linked_list_element(inactive_rigid_body_list, index, 0, 0);
	insert_linked_list_element_into_linked_list(new_element, inactive_rigid_body_list, 0);
	new_rb = (RIGID_BODY *)(new_element + 1);
	memset(new_rb, 0, sizeof(RIGID_BODY));
	if (name)
	{
		int length = strlen(name) + 1;

		new_rb->name = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL), length, 0);
		safe_sprintf(new_rb->name, length, "%s", name);
	}
	new_rb->id = index;
	new_rb->inertial_mass_type = inertial_mass_type;
	new_rb->en = en;
	new_rb->type = type;
	new_rb->energy = 1000.0f;
	new_rb->collision_flag = 1;
	if (OBJECT_3D_ID_VALID(object_id))
	{
		OBJECT_3D_BOUNDS *bounding_box = get_object_3d_collision_bounds(object_id);

		new_rb->x_min = bounding_box->x_min;
		new_rb->y_min = bounding_box->y_min;
		new_rb->z_min = bounding_box->z_min;
		new_rb->x_max = bounding_box->x_max;
		new_rb->y_max = bounding_box->y_max;
		new_rb->z_max = bounding_box->z_max;
		physics_data->object_id = object_id;
	}
	switch (type)
	{
		case RIGID_BODY_TYPE_CONE:
		case RIGID_BODY_TYPE_CUBE:
		case RIGID_BODY_TYPE_CYLINDER:
		case RIGID_BODY_TYPE_SPHERE:
		{
			int depth_loop;
			int loop;

			material_data = get_database_material_data("WOOD");
			new_rb->physics_linear_damping = 3.0f;
			VECTOR_SET(new_rb->physics_angular_damping, 1.0f, 1.0f, 1.0f, 0.0f);
			new_rb->body_data = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL), sizeof(SIMPLE_BODY_DATA), 0);
			memset(new_rb->body_data, 0, sizeof(SIMPLE_BODY_DATA));
			new_rb->position = &new_rb->simple_body_data->position_cm;
			new_rb->velocity = &new_rb->simple_body_data->velocity_cm;
			new_rb->attitude = &new_rb->simple_body_data->attitude;
			new_rb->number_of_collision_points = NUMBER_OF_BOX_POINTS;
			new_rb->collision_points = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL),
				new_rb->number_of_collision_points * sizeof(COLLISION_POINT), 0);
			memset(new_rb->collision_points, 0, new_rb->number_of_collision_points * sizeof(COLLISION_POINT));
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				SET_BOX_POINTS(new_rb, depth_loop);
				for (loop = 0; loop < new_rb->number_of_collision_points; loop++)
				{
					new_rb->collision_points[loop].coefficient_of_restitution = 0.05f;
					new_rb->collision_points[loop].friction_coe = 0.6f;
					new_rb->collision_points[loop].do_terrain_check = 1;
					new_rb->collision_points[loop].id = loop;
					new_rb->collision_points[loop].collision_type = COLLISION_POINT_TYPE_BODY;
					if (!new_rb->collision_points[loop].terrain_cache)
						new_rb->collision_points[loop].terrain_cache = create_3d_ground_elevation_cache(get_game_memory_pool(PHYSICS_POOL));
				}
			}
			break;
		}
		case RIGID_BODY_TYPE_CAR:
		{
			OBJECT_3D_SUB_OBJECT_SEARCH_DATA search;
			int wheel_loop;
			object_3d_id_number sub_index;
			int depth_loop;

			material_data = get_database_material_data("METAL");
			VECTOR_COPY(new_rb->physics_angular_damping, physics_vehicle_min_damping);
			new_rb->physics_linear_damping = 0.02f;
			new_rb->body_data = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL), sizeof(BODY_DATA), 0);
			memset(new_rb->body_data, 0, sizeof(BODY_DATA));
			new_rb->position = new_rb->body_data->position_cm;
			new_rb->velocity = new_rb->body_data->velocity_cm;
			new_rb->attitude = new_rb->body_data->attitude;
			new_rb->number_of_collision_points = NUMBER_OF_CAR_POINTS;
			new_rb->collision_points = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL),
				new_rb->number_of_collision_points * sizeof(COLLISION_POINT), 0);
			memset(new_rb->collision_points, 0, new_rb->number_of_collision_points * sizeof(COLLISION_POINT));
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				float y_min = MAX(new_rb->y_min, 0.34f);

				SET_POINT_POSITION(new_rb, 4, depth_loop, new_rb->x_min, y_min, new_rb->z_max);
				SET_POINT_POSITION(new_rb, 5, depth_loop, new_rb->x_max, y_min, new_rb->z_max);
				SET_POINT_POSITION(new_rb, 6, depth_loop, new_rb->x_min, y_min, 0.0f);
				SET_POINT_POSITION(new_rb, 7, depth_loop, new_rb->x_max, y_min, 0.0f);
				SET_POINT_POSITION(new_rb, 8, depth_loop, new_rb->x_min, y_min, new_rb->z_min);
				SET_POINT_POSITION(new_rb, 9, depth_loop, new_rb->x_max, y_min, new_rb->z_min);
				SET_POINT_POSITION(new_rb, 10, depth_loop, new_rb->x_min, new_rb->y_max, new_rb->z_max);
				SET_POINT_POSITION(new_rb, 11, depth_loop, new_rb->x_max, new_rb->y_max, new_rb->z_max);
				SET_POINT_POSITION(new_rb, 12, depth_loop, new_rb->x_min, new_rb->y_max, new_rb->z_min);
				SET_POINT_POSITION(new_rb, 13, depth_loop, new_rb->x_max, new_rb->y_max, new_rb->z_min);
				for (body_loop = NUMBER_OF_WHEELS; body_loop < NUMBER_OF_CAR_POINTS; body_loop++)
				{
					switch (body_loop)
					{
						case 4:
						case 5:
						case 6:
						case 7:
						case 8:
						case 9:
						case 10:
						case 11:
							new_rb->collision_points[body_loop].coefficient_of_restitution = 0.0f;
							break;
						default:
							new_rb->collision_points[body_loop].coefficient_of_restitution = 0.0f;
							break;
					}
					if (body_loop < 10)
						new_rb->collision_points[body_loop].friction_coe = 0.0f;
					else
						new_rb->collision_points[body_loop].friction_coe = 0.005f;
					new_rb->collision_points[body_loop].do_terrain_check = 1;
					new_rb->collision_points[body_loop].id = body_loop;
					new_rb->collision_points[body_loop].collision_type = COLLISION_POINT_TYPE_BODY;
					if (!new_rb->collision_points[body_loop].terrain_cache)
					{
						new_rb->collision_points[body_loop].terrain_cache = create_3d_ground_elevation_cache(get_game_memory_pool(PHYSICS_POOL));
						VECTOR_SET(new_rb->collision_points[body_loop].terrain_normal, 0.0f, 1.0f, 0.0f, 0.0f);
						VECTOR_COPY(new_rb->collision_points[body_loop].terrain_direction, new_rb->body_data->attitude[0].zv);
						VECTOR_COPY(new_rb->collision_points[body_loop].terrain_elevation_point, new_rb->body_data->position_cm[0]);
						VECTOR_ADD(new_rb->collision_points[body_loop].terrain_look_ahead_point, new_rb->body_data->position_cm[0],
							new_rb->body_data->attitude[0].zv);
						VECTOR_COPY(new_rb->collision_points[body_loop].terrain_look_behind_point, new_rb->body_data->position_cm[0]);
						VECTOR_SET(new_rb->collision_points[body_loop].terrain_look_ahead_normal, 0.0f, 1.0f, 0.0f, 0.0f);
						VECTOR_SET(new_rb->collision_points[body_loop].terrain_look_behind_normal, 0.0f, 1.0f, 0.0f, 0.0f);
						new_rb->collision_points[body_loop].terrain_amplitude = 0.0f;
						new_rb->collision_points[body_loop].on_surface_timer = 0.0f;
						new_rb->collision_points[body_loop].terrain_gap = 1.0f;
						new_rb->collision_points[body_loop].terrain_t_value = 0.0f;
					}
				}
				for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
				{
					INSTANCE_3D *inst3d;

					new_rb->collision_points[wheel_loop].do_terrain_check = 1;
					new_rb->collision_points[wheel_loop].coefficient_of_restitution = 0.3f;
					new_rb->collision_points[wheel_loop].friction_coe = 0.0f;
					if (!new_rb->collision_points[wheel_loop].wheel_data)
					{
						new_rb->collision_points[wheel_loop].wheel_data = safe_malloc_aligned_memory(get_game_memory_pool(PHYSICS_POOL),
							sizeof(WHEEL_DATA), 0);
						memset(new_rb->collision_points[wheel_loop].wheel_data, 0, sizeof(WHEEL_DATA));
					}
					sub_index = get_object_3d_sub_object_id_from_name(new_object_3d_id, car_hub_names[wheel_loop]);
					if (!validate_object_3d_id_number(sub_index))
					{
#line 1035 "\fr3\source\physics\physics.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("Sub object %s can't be found by the physics system. Trying to build car %s", car_hub_names[wheel_loop], new_rb->name);
					}
					inst3d = construct_game_3d_object(PHYSICS_POOL, physics_data->object_id);
					search.search_object = inst3d;
					search.sub_object_id = sub_index;
					search.search_depth = 0;
					if (find_object_3d_sub_object(&search) == SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND)
					{
						new_rb->collision_points[wheel_loop].id = wheel_loop;
						new_rb->collision_points[wheel_loop].collision_type = COLLISION_POINT_TYPE_WHEEL;
						new_rb->collision_points[wheel_loop].wheel_data->spring_extension[depth_loop] = 0.0f;
						VECTOR_SET(new_rb->collision_points[wheel_loop].wheel_data->friction_vector, 0.0f, 0.0f, 1.0f, 0.0f);
						if (!new_rb->collision_points[wheel_loop].terrain_cache)
						{
							new_rb->collision_points[wheel_loop].terrain_cache = create_3d_ground_elevation_cache(get_game_memory_pool(PHYSICS_POOL));
							VECTOR_SET(new_rb->collision_points[wheel_loop].terrain_normal, 0.0f, 1.0f, 0.0f, 0.0f);
							VECTOR_COPY(new_rb->collision_points[wheel_loop].terrain_direction, new_rb->body_data->attitude[0].zv);
							VECTOR_COPY(new_rb->collision_points[wheel_loop].terrain_elevation_point, new_rb->body_data->position_cm[0]);
							VECTOR_COPY(new_rb->collision_points[wheel_loop].terrain_look_behind_point, new_rb->body_data->position_cm[0]);
							VECTOR_ADD(new_rb->collision_points[wheel_loop].terrain_look_ahead_point, new_rb->body_data->position_cm[0],
								new_rb->body_data->attitude[0].zv);
							VECTOR_SET(new_rb->collision_points[wheel_loop].terrain_look_ahead_normal, 0.0f, 1.0f, 0.0f, 0.0f);
							VECTOR_SET(new_rb->collision_points[wheel_loop].terrain_look_behind_normal, 0.0f, 1.0f, 0.0f, 0.0f);
							new_rb->collision_points[wheel_loop].terrain_amplitude = 0.0f;
							new_rb->collision_points[wheel_loop].on_surface_timer = 0.0f;
							new_rb->collision_points[wheel_loop].terrain_gap = 1.0f;
							new_rb->collision_points[wheel_loop].terrain_t_value = 0.0f;
						}
						VECTOR_COPY(new_rb->collision_points[wheel_loop].position[depth_loop], search.result_sub_object->position);
						VECTOR_COPY(new_rb->collision_points[wheel_loop].wheel_data->original_position,
							new_rb->collision_points[wheel_loop].position[depth_loop]);
						new_rb->collision_points[wheel_loop].wheel_data->original_position.w = 0.0f;
					}
					destruct_game_3d_object(PHYSICS_POOL, inst3d);
				}
			}
			/* the right wheels mirror the left ones */
			VECTOR_COPY(new_rb->collision_points[1].wheel_data->original_position, new_rb->collision_points[0].wheel_data->original_position);
			new_rb->collision_points[1].wheel_data->original_position.x = new_rb->collision_points[1].wheel_data->original_position.x * -1.0f;
			new_rb->collision_points[1].wheel_data->original_position.w = 0.0f;
			VECTOR_COPY(new_rb->collision_points[3].wheel_data->original_position, new_rb->collision_points[2].wheel_data->original_position);
			new_rb->collision_points[3].wheel_data->original_position.x = new_rb->collision_points[3].wheel_data->original_position.x * -1.0f;
			new_rb->collision_points[3].wheel_data->original_position.w = 0.0f;
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				VECTOR_COPY(new_rb->collision_points[1].position[depth_loop], new_rb->collision_points[0].position[depth_loop]);
				new_rb->collision_points[1].position[depth_loop].x = new_rb->collision_points[1].position[depth_loop].x * -1.0f;
				VECTOR_COPY(new_rb->collision_points[3].position[depth_loop], new_rb->collision_points[2].position[depth_loop]);
				new_rb->collision_points[3].position[depth_loop].x = new_rb->collision_points[3].position[depth_loop].x * -1.0f;
			}
			new_rb->collision_points[0].force_type = PHYSICS_FORCE_FRICTION_FRONT_LEFT;
			new_rb->collision_points[1].force_type = PHYSICS_FORCE_FRICTION_FRONT_RIGHT;
			new_rb->collision_points[2].force_type = PHYSICS_FORCE_FRICTION_BACK_LEFT;
			new_rb->collision_points[3].force_type = PHYSICS_FORCE_FRICTION_BACK_RIGHT;
			break;
		}
		default:
			log_printf(LOG_FILENAME, "WARNING: Unknown physics type %d", type);
			break;
	}
	initialise_rigid_body(new_rb, en, object_id, inertial_mass_type, material_data);
	physics_data->rigid_body_list_index = get_rigid_body_list_index(new_rb);
	rigid_body_created_count++;
	set_rigid_body_active(new_rb, 1);
	return new_rb;
}

// FUNCTION: 0x4fb640
void initialise_rigid_body(RIGID_BODY *rb, ENTITY *en, object_3d_id_number object_id, int inertial_mass_type,
	struct DATABASE_MATERIAL_STRUCT *material_data)
{
	SURFACE_STRUCT *track_surface = get_current_track_surface_info_data();
	PHYSICS_DATA *physics_data = PHYSICS_DATA_PTR(rb->id);
	DATABASE_SETUP *car_setup_data = physics_data->car_setup_data;
	DATABASE_BODY *body;
	VECTOR pos;
	VIEWPOINT attitude;
	int loop;
	int depth_loop;
	int point_loop;

	physics_data->rb = rb;
	rb->inertial_mass_type = inertial_mass_type;
	rb->en = en;
	if (en)
	{
		VIEWPOINT *viewpoint;

		((CAR_ENTITY *)en->data)->physics = (struct CAR_PHYSICS_STRUCT *)rb;
		viewpoint = &((CAR_ENTITY *)en->data)->viewpoint;
		pos = viewpoint->position;
		copy_matrix(&attitude, viewpoint);
	}
	else
	{
		pos.x = 0.0f;
		pos.y = 0.0f;
		pos.z = 0.0f;
		pos.w = 0.0f;
		set_4d_identity_matrix(&attitude);
	}
	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
		{
			VECTOR_COPY(rb->body_data->position_cm[depth_loop], pos);
			VECTOR_COPY(rb->body_data->attitude[depth_loop].xv, attitude.xv);
			VECTOR_COPY(rb->body_data->attitude[depth_loop].yv, attitude.yv);
			VECTOR_COPY(rb->body_data->attitude[depth_loop].zv, attitude.zv);
			rb->body_data->attitude[depth_loop].xv.w = 0.0f;
			rb->body_data->attitude[depth_loop].yv.w = 0.0f;
			rb->body_data->attitude[depth_loop].zv.w = 0.0f;
			set_zero_matrix(&rb->body_data->delta_attitude[depth_loop]);
		}
	}
	else
	{
		VECTOR_COPY(rb->simple_body_data->position_cm, pos);
		VECTOR_COPY(rb->simple_body_data->attitude.xv, attitude.xv);
		VECTOR_COPY(rb->simple_body_data->attitude.yv, attitude.yv);
		VECTOR_COPY(rb->simple_body_data->attitude.zv, attitude.zv);
		rb->simple_body_data->attitude.xv.w = 0.0f;
		rb->simple_body_data->attitude.yv.w = 0.0f;
		rb->simple_body_data->attitude.zv.w = 0.0f;
		set_zero_matrix(&rb->simple_body_data->delta_attitude);
	}
	VECTOR_SET(rb->body_data_scaling_vector, 1.0f, 1.0f, 1.0f, 1.0f);
	if (en && en->type == ENTITY_TYPE_OBSTACLE)
	{
		OBSTACLE_ENTITY *raw;

		raw = en->data;
		VECTOR_COPY(rb->body_data_scaling_vector, raw->scale);
	}
	if (OBJECT_3D_ID_VALID(object_id))
	{
		OBJECT_3D_BOUNDS *bounding_box = get_object_3d_collision_bounds(object_id);

		rb->x_min = bounding_box->x_min;
		rb->y_min = bounding_box->y_min;
		rb->z_min = bounding_box->z_min;
		rb->x_max = bounding_box->x_max;
		rb->y_max = bounding_box->y_max;
		rb->z_max = bounding_box->z_max;
	}
	else
	{
		rb->x_min = -1.0f;
		rb->y_min = -1.0f;
		rb->z_min = -1.0f;
		rb->x_max = 1.0f;
		rb->y_max = 1.0f;
		rb->z_max = 1.0f;
	}
	switch (rb->type)
	{
		case RIGID_BODY_TYPE_CONE:
			if (en)
				body = (DATABASE_BODY *)((OBSTACLE_ENTITY *)en->data)->body;
			else
				body = get_database_body_data("CONE");
			if (!car_states[rb->id].point_mass_list)
				car_states[rb->id].point_mass_list = get_database_body_point_mass_list(body);
			if (!car_states[rb->id].collision_sphere_list)
				car_states[rb->id].collision_sphere_list = get_database_body_collision_sphere_list(body);
			break;
		case RIGID_BODY_TYPE_CUBE:
			if (en)
				body = (DATABASE_BODY *)((OBSTACLE_ENTITY *)en->data)->body;
			else
				body = get_database_body_data("CUBE");
			if (!car_states[rb->id].point_mass_list)
				car_states[rb->id].point_mass_list = get_database_body_point_mass_list(body);
			if (!car_states[rb->id].collision_sphere_list)
				car_states[rb->id].collision_sphere_list = get_database_body_collision_sphere_list(body);
			break;
		case RIGID_BODY_TYPE_CYLINDER:
			if (en)
				body = (DATABASE_BODY *)((OBSTACLE_ENTITY *)en->data)->body;
			else
				body = get_database_body_data("CYLINDER");
			if (!car_states[rb->id].point_mass_list)
				car_states[rb->id].point_mass_list = get_database_body_point_mass_list(body);
			if (!car_states[rb->id].collision_sphere_list)
				car_states[rb->id].collision_sphere_list = get_database_body_collision_sphere_list(body);
			break;
		case RIGID_BODY_TYPE_SPHERE:
			if (en)
				body = (DATABASE_BODY *)((OBSTACLE_ENTITY *)en->data)->body;
			else
				body = get_database_body_data("SPHERE");
			if (!car_states[rb->id].point_mass_list)
				car_states[rb->id].point_mass_list = get_database_body_point_mass_list(body);
			if (!car_states[rb->id].collision_sphere_list)
				car_states[rb->id].collision_sphere_list = get_database_body_collision_sphere_list(body);
			break;
		case RIGID_BODY_TYPE_CAR:
			break;
	}
	calculate_centre_of_mass_and_inertia_tensor(rb, car_states[rb->id].point_mass_list, en);
	switch (rb->type)
	{
		case RIGID_BODY_TYPE_CONE:
		case RIGID_BODY_TYPE_CUBE:
		case RIGID_BODY_TYPE_CYLINDER:
			for (loop = 0; loop < rb->number_of_collision_points; loop++)
			{
				rb->collision_points[loop].coefficient_of_restitution = 0.01f;
				rb->collision_points[loop].friction_coe = 0.6f;
				if (rb->type == RIGID_BODY_TYPE_CONE)
				{
					rb->collision_points[loop].coefficient_of_restitution = 0.2f;
					rb->collision_points[loop].friction_coe = 0.02f;
				}
				rb->collision_points[loop].collision_type = COLLISION_POINT_TYPE_BODY;
			}
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				SET_BOX_POINTS(rb, depth_loop);
			}
			rb->physics_linear_damping = physics_linear_damping;
			VECTOR_COPY(rb->physics_angular_damping, physics_vehicle_base_damping);
			break;
		case RIGID_BODY_TYPE_SPHERE:
			for (loop = 0; loop < rb->number_of_collision_points; loop++)
			{
				rb->collision_points[loop].coefficient_of_restitution = 0.5f;
				rb->collision_points[loop].friction_coe = 0.3f;
				rb->collision_points[loop].collision_type = COLLISION_POINT_TYPE_SPHERE;
			}
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				/* source uncertain (docs/uncertain-matches.md): the commas between the calls. The compiler's block has to end after point 4's x,
					and with the members as statements, `w = 0.0f, x = ...` is the statement that crosses its limit of 75 instructions */
				SET_POINT_MEMBERS(rb, 0, depth_loop, 0.0f, rb->y_min, 0.0f),
				SET_POINT_MEMBERS(rb, 1, depth_loop, 0.0f, rb->y_min, 0.0f),
				SET_POINT_MEMBERS(rb, 2, depth_loop, 0.0f, rb->y_min, 0.0f),
				SET_POINT_MEMBERS(rb, 3, depth_loop, 0.0f, 0.0f, rb->z_min),
				SET_POINT_MEMBERS(rb, 4, depth_loop, 0.0f, 0.0f, rb->z_max),
				SET_POINT_MEMBERS(rb, 5, depth_loop, rb->x_min, 0.0f, 0.0f),
				SET_POINT_MEMBERS(rb, 6, depth_loop, rb->x_max, 0.0f, 0.0f),
				SET_POINT_MEMBERS(rb, 7, depth_loop, 0.0f, rb->y_max, 0.0f);
			}
			VECTOR_SET(rb->physics_angular_damping, 0.15f, 0.15f, 0.15f, 0.0f);
			VECTOR_SET(rb->simple_body_data->torque, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->simple_body_data->linear_force, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->simple_body_data->velocity_cm, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->simple_body_data->acceleration_cm, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->simple_body_data->angular_momentum, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->simple_body_data->angular_velocity, 0.0f, 0.0f, 0.0f, 0.0f);
			break;
		case RIGID_BODY_TYPE_CAR:
		default:
			VECTOR_COPY(rb->physics_angular_damping, physics_vehicle_min_damping);
			memset(rb->body_data->torque, 0, sizeof(rb->body_data->torque));
			memset(rb->body_data->linear_force, 0, sizeof(rb->body_data->linear_force));
			memset(rb->body_data->velocity_cm, 0, sizeof(rb->body_data->velocity_cm));
			memset(rb->body_data->acceleration_cm, 0, sizeof(rb->body_data->acceleration_cm));
			memset(rb->body_data->angular_momentum, 0, sizeof(rb->body_data->angular_momentum));
			memset(rb->body_data->angular_velocity, 0, sizeof(rb->body_data->angular_velocity));
			break;
	}
	for (depth_loop = 1; depth_loop < NUM_GAMEPLAY_MODIFICATION_TYPES; depth_loop++)
		physics_data->use_gameplay_modification[depth_loop] = 1;
	physics_data->gameplay_low_speed_grip_max_speed = 3.0f;
	physics_data->gameplay_low_speed_grip_multiplier = 1.0f;
	if (en)
	{
		physics_data->interpolant = ((CAR_ENTITY *)en->data)->interpolant;
		physics_data->total_interpolant = ((CAR_ENTITY *)en->data)->total_interpolant;
		physics_data->current_vertex = ((CAR_ENTITY *)en->data)->current_vertex;
	}
	rb->collided_count = 0;
	rb->next_free_force = 0;
	VECTOR_SET(rb->delta_velocity_cm, 0.0f, 0.0f, 0.0f, 0.0f);
	for (point_loop = 0; point_loop < rb->number_of_collision_points; point_loop++)
	{
		VECTOR point;
		float ground_elevation;

		multiply_3d_matrix_vector(&rb->collision_points[point_loop].world_position, &attitude, &rb->collision_points[point_loop].position[0]);
		if (rb->collision_points[point_loop].wheel_data)
			multiply_3d_matrix_vector(&rb->collision_points[point_loop].wheel_data->world_original_position, &attitude,
				&rb->collision_points[point_loop].wheel_data->original_position);
		VECTOR_ADD(point, pos, rb->collision_points[point_loop].world_position);
		get_3d_ground_elevation(point, 0, &ground_elevation, &rb->collision_points[point_loop].terrain_normal, rb->collision_points[point_loop].terrain_cache);
		point.y = ground_elevation;
		VECTOR_COPY(rb->collision_points[point_loop].terrain_elevation_point, point);
		rb->collision_points[point_loop].terrain_normal.w = 0.0f;
		VECTOR_COPY(rb->collision_points[point_loop].terrain_look_behind_point, rb->collision_points[point_loop].terrain_elevation_point);
		VECTOR_ADD(rb->collision_points[point_loop].terrain_look_ahead_point, rb->collision_points[point_loop].terrain_elevation_point, attitude.zv);
		rb->collision_points[point_loop].terrain_look_ahead_point.y = rb->collision_points[point_loop].terrain_elevation_point.y;
		VECTOR_COPY(rb->collision_points[point_loop].terrain_look_ahead_normal, rb->collision_points[point_loop].terrain_normal);
		VECTOR_COPY(rb->collision_points[point_loop].terrain_look_behind_normal, rb->collision_points[point_loop].terrain_normal);
		VECTOR_COPY(rb->collision_points[point_loop].terrain_direction, attitude.zv);
		rb->collision_points[point_loop].texture_id = get_3d_ground_last_elevation_system_texture(rb->collision_points[point_loop].terrain_cache);
		if (OBJECT_3D_ID_VALID(rb->collision_points[point_loop].texture_id))
			rb->collision_points[point_loop].texture_index = (unsigned int)rb->collision_points[point_loop].texture_id >> 16;
		rb->collision_points[point_loop].surface_type = track_surface->type;
		rb->collision_points[point_loop].sliding = 0;
		rb->collision_points[point_loop].terrain_collision = 0;
		rb->collision_points[point_loop].terrain_amplitude = 0.0f;
		rb->collision_points[point_loop].on_surface_timer = 0.0f;
		rb->collision_points[point_loop].terrain_gap = 1.0f;
		rb->collision_points[point_loop].terrain_t_value = 0.0f;
		if (rb->collision_points[point_loop].wheel_data)
		{
			VECTOR world_friction_vector;
			float roll;
			int axel_type = AXEL_TYPE(point_loop);

			VECTOR_SET(rb->collision_points[point_loop].wheel_data->friction_vector, 0.0f, 0.0f, 1.0f, 0.0f);
			roll = (float)atan2(-attitude.xv.y, attitude.yv.y);
			multiply_3d_matrix_vector(&world_friction_vector, &attitude, &rb->collision_points[point_loop].wheel_data->friction_vector);
			get_3d_matrix_from_unit_vector_and_roll(&rb->collision_points[point_loop].wheel_data->world_friction_attitude, &world_friction_vector, roll);
			VECTOR_SET(rb->collision_points[point_loop].wheel_data->raw_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->collision_points[point_loop].wheel_data->actual_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
			VECTOR_SET(rb->collision_points[point_loop].wheel_data->dynamic_actual_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
			rb->collision_points[point_loop].wheel_data->x_fmax = 0.0f;
			rb->collision_points[point_loop].wheel_data->z_fmax = 0.0f;
			rb->collision_points[point_loop].wheel_data->world_camber_angle_cosine = 0.0f;
			rb->collision_points[point_loop].wheel_data->model_camber_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->delta_wheel_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->wheel_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->friction_max = 0.0f;
			rb->collision_points[point_loop].wheel_data->friction_value = 0.0f;
			rb->collision_points[point_loop].wheel_data->gameplay_friction_value_addition = 0.0f;
			rb->collision_points[point_loop].wheel_data->rpm = 0.0f;
			rb->collision_points[point_loop].wheel_data->wheel_heading = 0.0f;
			rb->collision_points[point_loop].wheel_data->raw_slip_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->slip_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->slip_ratio = 0.0f;
			rb->collision_points[point_loop].wheel_data->lateral_wheel_slip_angle = 0.0f;
			rb->collision_points[point_loop].wheel_data->longitudinal_wheel_slip_ratio = 0.0f;
			rb->collision_points[point_loop].wheel_data->delta_extension = 0.0f;
			for (depth_loop = 0; depth_loop < NUMBER_OF_DEPTHS; depth_loop++)
			{
				rb->collision_points[point_loop].position[depth_loop].y = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_tension[depth_loop] = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_acceleration[depth_loop] = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_damping[depth_loop] = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_velocity[depth_loop] = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_extension[depth_loop] = 0.0f;
				rb->collision_points[point_loop].wheel_data->spring_extension[depth_loop] = rb->collision_points[point_loop].wheel_data->original_position.y -
					rb->collision_points[point_loop].position[depth_loop].y - SETUP(car_setup_data->suspension_natural_length, axel_type);
			}
		}
	}
}

// FUNCTION: 0x4fccc0
void destroy_rigid_body(void *rb_data)
{
	RIGID_BODY *destroy_rb = rb_data;
	int collision_loop;

	rigid_body_count--;
	set_physics_input_data_flag(destroy_rb->id, 0);
	clear_physics_input_data(destroy_rb->id, 1);
	set_rigid_body_active(destroy_rb, 0);
	if (destroy_rb->name)
		safe_free(get_game_memory_pool(PHYSICS_POOL), destroy_rb->name);
	if (destroy_rb->body_data || destroy_rb->simple_body_data)
	{
		if (destroy_rb->type == RIGID_BODY_TYPE_CAR)
			safe_free(get_game_memory_pool(PHYSICS_POOL), destroy_rb->body_data);
		else
			safe_free(get_game_memory_pool(PHYSICS_POOL), destroy_rb->simple_body_data);
		destroy_rb->body_data = NULL;
	}
	if (destroy_rb->collision_points)
	{
		for (collision_loop = 0; collision_loop < destroy_rb->number_of_collision_points; collision_loop++)
		{
			if (destroy_rb->collision_points[collision_loop].terrain_cache)
			{
				destroy_3d_ground_elevation_cache(get_game_memory_pool(PHYSICS_POOL), destroy_rb->collision_points[collision_loop].terrain_cache);
				destroy_rb->collision_points[collision_loop].terrain_cache = NULL;
			}
			if (destroy_rb->collision_points[collision_loop].wheel_data)
			{
				safe_free(get_game_memory_pool(PHYSICS_POOL), destroy_rb->collision_points[collision_loop].wheel_data);
				destroy_rb->collision_points[collision_loop].wheel_data = NULL;
			}
		}
		safe_free(get_game_memory_pool(PHYSICS_POOL), destroy_rb->collision_points);
	}
}

/* true for NaN as well */
#define OUT_OF_RANGE(value, limit) ((value) < -(limit) || (value) > (limit) || (value) != (value))
#define MAX_POSITION 99999.0f
#define MAX_VELOCITY 9999.0f

/* Reads a vector of the body's data, resets the components that have run away and takes such a body out of the simulation. */
#define VERIFY_COMPONENT(value, limit, reset) \
	if (OUT_OF_RANGE(value, limit)) \
	{ \
		value = reset; \
		changed = 1; \
	}
#define VERIFY_BODY_VECTOR(rb, member, x_, y_, z_, limit, reset) \
	changed = 0; \
	if ((rb)->type == RIGID_BODY_TYPE_CAR) \
	{ \
		x_ = (rb)->body_data->member[0].x; \
		y_ = (rb)->body_data->member[0].y; \
		z_ = (rb)->body_data->member[0].z; \
	} \
	else \
	{ \
		x_ = (rb)->simple_body_data->member.x; \
		y_ = (rb)->simple_body_data->member.y; \
		z_ = (rb)->simple_body_data->member.z; \
	} \
	VERIFY_COMPONENT(x_, limit, reset) \
	VERIFY_COMPONENT(y_, limit, reset) \
	VERIFY_COMPONENT(z_, limit, reset) \
	if (changed) \
	{ \
		set_rigid_body_active(rb, 0); \
		if ((rb)->type == RIGID_BODY_TYPE_CAR) \
			VECTOR_SET((rb)->body_data->member[0], x_, y_, z_, 0.0f); \
		else \
			VECTOR_SET((rb)->simple_body_data->member, x_, y_, z_, 0.0f); \
	}

/* Stops the bodies whose numbers have run away. */
// FUNCTION: 0x4fce00
void verify_rigid_bodies(void)
{
	float angular_velocity_y;
	float velocity_x;
	float position_y;
	float velocity_y;
	float position_x;
	LINKED_LIST_ELEMENT *list_element;
	float angular_velocity_x;
	float position_z;
	float velocity_z;
	int changed;
	float angular_velocity_z;
	int loop;

	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = list_element->next)
		{
			RIGID_BODY *rb = (RIGID_BODY *)(list_element + 1);

			if (rb->active_flag)
			{
				VERIFY_BODY_VECTOR(rb, position_cm, position_x, position_y, position_z, MAX_POSITION, MAX_POSITION);
				VERIFY_BODY_VECTOR(rb, velocity_cm, velocity_x, velocity_y, velocity_z, MAX_VELOCITY, 0.0f);
				VERIFY_BODY_VECTOR(rb, angular_velocity, angular_velocity_x, angular_velocity_y, angular_velocity_z, MAX_VELOCITY, 0.0f);
			}
		}
	}
}

/* Turns what depends on the bodies' attitudes for the next step. */
// FUNCTION: 0x4fd2e0
void update_physics_pre_stage(int iteration)
{
	int list_loop;
	LINKED_LIST_ELEMENT *list_element;

	average_number_of_terrain_checks *= number_of_terrain_check_frames;
	number_of_terrain_check_frames += 1.0f;
	average_number_of_terrain_checks += number_of_terrain_checks;
	average_number_of_terrain_checks /= number_of_terrain_check_frames;
	if (number_of_terrain_checks > maximum_number_of_terrain_checks)
		maximum_number_of_terrain_checks = number_of_terrain_checks;
	number_of_terrain_checks = 0.0f;
	for (list_loop = 0; list_loop < NUMBER_OF_RIGID_BODY_LISTS; list_loop++)
	{
		for (list_element = rigid_body_list[list_loop]->first_element; list_element; list_element = list_element->next)
		{
			RIGID_BODY *rb = (RIGID_BODY *)(list_element + 1);
			VIEWPOINT attitude;
			VECTOR normalised_velocity;
			VECTOR velocity;
			VECTOR angular_velocity;
			PHYSICS_DATA *physics_data;
			int loop;

			if (rb->type == RIGID_BODY_TYPE_CAR)
			{
				copy_matrix(&attitude, &rb->body_data->attitude[0]);
				VECTOR_COPY(velocity, rb->body_data->velocity_cm[0]);
				VECTOR_COPY(angular_velocity, rb->body_data->angular_velocity[0]);
			}
			else
			{
				copy_matrix(&attitude, &rb->simple_body_data->attitude);
				VECTOR_COPY(velocity, rb->simple_body_data->velocity_cm);
				VECTOR_COPY(angular_velocity, rb->simple_body_data->angular_velocity);
				((OBSTACLE_ENTITY *)rb->en->data)->nearest_sqr_range = MAX_FLOAT;
			}
			physics_data = PHYSICS_DATA_PTR(rb->id);
			physics_data->unread_flag = 0;
			multiply_3d_matrix_vector(&rb->world_centre_of_gravity, &attitude, &rb->centre_of_gravity);
			multiply_3d_matrix_vector(&rb->world_angular_velocity_zero_depth, &attitude, &angular_velocity);
			rb->heading = (float)atan2(attitude.zv.x, attitude.zv.z);
			for (loop = 0; loop < rb->number_of_collision_points; loop++)
			{
				multiply_3d_matrix_vector(&rb->collision_points[loop].world_position, &attitude, &rb->collision_points[loop].position[0]);
				if (rb->collision_points[loop].wheel_data)
					multiply_3d_matrix_vector(&rb->collision_points[loop].wheel_data->world_original_position, &attitude,
						&rb->collision_points[loop].wheel_data->original_position);
			}
			switch (rb->type)
			{
				case RIGID_BODY_TYPE_CUBE:
					pre_check_cube_with_ground(rb, rigid_body_delta_time);
					break;
				case RIGID_BODY_TYPE_SPHERE:
				{
					/* the lowest points lie in the direction of movement */
					vector_xyz_safe_normalise_function(&normalised_velocity, &velocity);
					SET_POINT_POSITION(rb, 0, 0, 0.0f, rb->y_min, 0.0f);
					SET_POINT_POSITION(rb, 1, 0, normalised_velocity.x * SIN_25_DEG * rb->x_max, rb->y_min * COS_25_DEG,
						normalised_velocity.z * SIN_25_DEG * rb->z_max);
					SET_POINT_POSITION(rb, 2, 0, normalised_velocity.x * SIN_70_DEG * rb->x_max, rb->y_min * COS_70_DEG,
						normalised_velocity.z * SIN_70_DEG * rb->z_max);
					SET_POINT_POSITION(rb, 3, 0, 0.0f, 0.0f, rb->z_min);
					SET_POINT_POSITION(rb, 4, 0, 0.0f, 0.0f, rb->z_max);
					SET_POINT_POSITION(rb, 5, 0, rb->x_min, 0.0f, 0.0f);
					SET_POINT_POSITION(rb, 6, 0, rb->x_max, 0.0f, 0.0f);
					SET_POINT_POSITION(rb, 7, 0, 0.0f, rb->y_max, 0.0f);
					for (loop = 0; loop < rb->number_of_collision_points; loop++)
						multiply_3d_transpose_matrix_vector(&rb->collision_points[loop].position[0], &attitude, &rb->collision_points[loop].position[0]);
					break;
				}
				case RIGID_BODY_TYPE_CAR:
					pre_check_vehicle_with_ground(rb, rigid_body_delta_time);
					break;
			}
			if (!iteration)
			{
				physics_data = PHYSICS_DATA_PTR(rb->id);
				for (loop = 0; loop < 9; loop++)
					physics_data->events[loop] = 0;
			}
		}
	}
}

// FUNCTION: 0x4fd850
void update_rigid_bodies(int iteration, int number_of_iterations)
{
	LINKED_LIST_ELEMENT *list_element;
	RIGID_BODY *rb;
	float delta_time;
	int loop;

	get_gameflow_current_track_element();
	delta_time = rigid_body_delta_time;
	rigid_body_frame_count++;
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = list_element->next)
		{
			rb = (RIGID_BODY *)(list_element + 1);
			if (!iteration)
			{
				rb->collision_type_range = MAX_FLOAT;
				rb->collision_type = 1;
			}
			collision_check_with_ground(rb, delta_time);
		}
	}
	/* a body is checked against the others of its list and those of the next one */
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		int next_loop = loop + 1;

		if (next_loop >= NUMBER_OF_RIGID_BODY_LISTS)
			next_loop -= NUMBER_OF_RIGID_BODY_LISTS;
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = list_element->next)
		{
			rb = (RIGID_BODY *)(list_element + 1);
			if (rb->type == RIGID_BODY_TYPE_CAR)
				collision_check_rigid_body_wall(rb, delta_time);
			if (get_linked_list_number_of_elements(rigid_body_list[loop]) > 1)
				collision_check_rigid_body_rigid_body(rb, NULL, list_element, delta_time);
			if (get_linked_list_number_of_elements(rigid_body_list[next_loop]) > 0)
				collision_check_rigid_body_rigid_body(rb, rigid_body_list[next_loop], NULL, delta_time);
		}
	}
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = list_element->next)
		{
			rb = (RIGID_BODY *)(list_element + 1);
			if (rb->type == RIGID_BODY_TYPE_CAR)
			{
				integrate_quantities(rb, delta_time);
				update_gameplay_physics_modifications(rb);
				VECTOR_SET(rb->body_data->linear_force[0], 0.0f, 0.0f, 0.0f, 0.0f);
				VECTOR_SET(rb->body_data->torque[0], 0.0f, 0.0f, 0.0f, 0.0f);
			}
			else
			{
				integrate_quantities_simple(rb, delta_time);
				VECTOR_SET(rb->simple_body_data->linear_force, 0.0f, 0.0f, 0.0f, 0.0f);
				VECTOR_SET(rb->simple_body_data->torque, 0.0f, 0.0f, 0.0f, 0.0f);
				rb->energy = get_rigid_body_energy(rb);
			}
		}
	}
	for (loop = 0; loop < NUMBER_OF_RIGID_BODY_LISTS; loop++)
	{
		for (list_element = rigid_body_list[loop]->first_element; list_element; list_element = list_element->next)
		{
			rb = (RIGID_BODY *)(list_element + 1);
			update_rigid_body_list_index(rb, list_element);
		}
	}
	verify_rigid_bodies();
	rigid_body_frame_count++;
}

// FUNCTION: 0x4fdad0
void set_physics_input_data(ENTITY *car_en, int physics_id)
{
	DATABASE_MATERIAL *material_data;
	ENTITY *driver_en;
	struct DATABASE_CONTROL_STRUCT *control_data;
	DATABASE_GEARBOX *gearbox_data;
	DATABASE_ENGINE *engine_data;
	DATABASE_CAR *car_data;
	struct DATABASE_BRAKE_STRUCT *brake_data;
	int wheel_loop;
	DATABASE_BODY *body_data;
	int player_id;
	int axel_type;
	DATABASE_SETUP *car_setup_data;

	memset(&car_states[physics_id], 0, sizeof(PHYSICS_DATA));
	driver_en = fn_get_entity_parent[car_en->type][LIST_TYPE_CAR](car_en, LIST_TYPE_CAR);
	player_id = ((DRIVER_ENTITY *)driver_en->data)->player_index;
	car_data = (DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data;
	car_setup_data = car_data->setup;
	control_data = car_data->control;
	brake_data = car_data->brake;
	body_data = car_data->body;
	engine_data = car_data->engine;
	gearbox_data = car_data->gearbox;
	material_data = get_database_material_data("METAL");
	car_states[physics_id].race_state = 1;
	car_states[physics_id].valid_data_flag = 1;
	car_states[physics_id].control_type = ((CAR_ENTITY *)car_en->data)->control_type;
	if (car_states[physics_id].control_type == CONTROL_TYPE_PLAYER)
		car_states[physics_id].controller = player_id;
	else
		car_states[physics_id].controller = 0;
	car_states[physics_id].object_id = ((CAR_ENTITY *)car_en->data)->object_id;
	car_states[physics_id].events[PHYSICS_EVENT_BACKFIRE] = 0;
	car_states[physics_id].team_index = 0;
	car_states[physics_id].current_vertex = 0;
	car_states[physics_id].gear = 2;
	for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
		car_states[physics_id].skid_status[wheel_loop] = 0;
	car_states[physics_id].interpolant = 0.0f;
	car_states[physics_id].total_interpolant = 0.0f;
	car_states[physics_id].flywheel_rpm = 1500.0f;
	car_states[physics_id].track_length = 1000.0f;
	car_states[physics_id].speed = 0.0f;
	car_states[physics_id].max_speed = 100.0f;
	car_states[physics_id].average_speed = 100.0f;
	car_states[physics_id].slip_stream_wind.x = 0.0f;
	car_states[physics_id].slip_stream_wind.y = 0.0f;
	car_states[physics_id].slip_stream_wind.z = 0.0f;
	car_states[physics_id].slip_stream_wind.w = 0.0f;
	car_states[physics_id].car_data = car_data;
	car_states[physics_id].car_setup_data = car_setup_data;
	car_states[physics_id].control_data = control_data;
	car_states[physics_id].body_data = body_data;
	car_states[physics_id].gearbox_data = gearbox_data;
	car_states[physics_id].engine_data = engine_data;
	car_states[physics_id].brake_data = brake_data;
	car_states[physics_id].material_data = material_data;
	for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
	{
		axel_type = AXEL_TYPE(wheel_loop);
		car_states[physics_id].tyre_data[wheel_loop] = CAR_TYRES((DATABASE_CAR *)((CAR_ENTITY *)car_en->data)->car_data)[axel_type];
	}
	car_states[physics_id].point_mass_list = get_database_body_point_mass_list(body_data);
	car_states[physics_id].collision_sphere_list = get_database_body_collision_sphere_list(body_data);
}

// FUNCTION: 0x4fdcf0
void clear_physics_input_data(int physics_id, int full_clear)
{
	int wheel_loop;

	if (full_clear)
	{
		car_states[physics_id].controller = 0;
		car_states[physics_id].object_id = 0;
		car_states[physics_id].rb = NULL;
		car_states[physics_id].car_setup_data = NULL;
		car_states[physics_id].car_data = NULL;
		car_states[physics_id].control_data = NULL;
		car_states[physics_id].gearbox_data = NULL;
		car_states[physics_id].engine_data = NULL;
		car_states[physics_id].brake_data = NULL;
		car_states[physics_id].valid_data_flag = 0;
		car_states[physics_id].body_data = NULL;
		car_states[physics_id].object_id = INVALID_OBJECT_3D_ID;
		car_states[physics_id].control_type = 1;
		car_states[physics_id].point_mass_list = NULL;
		car_states[physics_id].collision_sphere_list = NULL;
		for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
			car_states[physics_id].tyre_data[wheel_loop] = NULL;
	}
	car_states[physics_id].race_state = 1;
	car_states[physics_id].events[PHYSICS_EVENT_BACKFIRE] = 0;
	car_states[physics_id].team_index = 0;
	car_states[physics_id].current_vertex = 0;
	car_states[physics_id].gear = 2;
	for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
	{
		car_states[physics_id].skid_status[wheel_loop] = 0;
		car_states[physics_id].wheel_height[wheel_loop] = 0.0f;
		car_states[physics_id].wheel_heading[wheel_loop] = 0.0f;
		car_states[physics_id].wheel_camber[wheel_loop] = 0.0f;
		car_states[physics_id].wheel_rpm[wheel_loop] = 0.0f;
		car_states[physics_id].brake_temperature[wheel_loop] = 0.0f;
	}
	car_states[physics_id].total_interpolant = 0.0f;
	car_states[physics_id].interpolant = 0.0f;
	car_states[physics_id].flywheel_rpm = 1500.0f;
	car_states[physics_id].track_length = 1000.0f;
	car_states[physics_id].speed = 0.0f;
	car_states[physics_id].max_speed = 100.0f;
	car_states[physics_id].average_speed = 100.0f;
	car_states[physics_id].slip_stream_wind.x = 0.0f;
	car_states[physics_id].slip_stream_wind.y = 0.0f;
	car_states[physics_id].slip_stream_wind.z = 0.0f;
	car_states[physics_id].slip_stream_wind.w = 0.0f;
}

/* Damps the rotation of a car the more the faster it goes. The sea and the streams push the player's car down their slope until it moves as
   fast as they do. */
// FUNCTION: 0x4fde60
void update_gameplay_physics_modifications(RIGID_BODY *rb)
{
	VECTOR velocity;
	VECTOR direction;
	VECTOR damping;
	float force;
	int in_water;
	VECTOR offset;
	VECTOR rotation;
	PHYSICS_DATA *physics_data;

	physics_data = PHYSICS_DATA_PTR(rb->id);
	if (physics_data->use_gameplay_modification[GAMEPLAY_MODIFICATION_INCREASE_DAMPING] && rb->type == RIGID_BODY_TYPE_CAR)
	{
		float speed_factor;
		float normalised_speed;
		CAR_MODEL *car_model;
		float speed;
		CAR_ENTITY *raw;

		raw = rb->en->data;
		car_model = (CAR_MODEL *)raw->car_model;
		speed = raw->speed;
		normalised_speed = speed / physics_max_damping_speed;
		speed_factor = CLAMP(normalised_speed, 0.0f, 1.0f);
		damping.x = (float)fabs(rb->body_data->angular_velocity[0].x);
		damping.y = (float)fabs(rb->body_data->angular_velocity[0].y);
		damping.z = (float)fabs(rb->body_data->angular_velocity[0].z);
		damping.w = (float)fabs(rb->body_data->angular_velocity[0].w);
		VECTOR_SCALE(damping, damping, speed_factor);
		vector_xyzw_interpolate_function(&rb->physics_angular_damping, &physics_vehicle_min_damping, &physics_vehicle_max_damping, speed_factor);
		VECTOR_ADD(rb->physics_angular_damping, rb->physics_angular_damping, damping);
		if (car_model->slide && rb->world_angular_velocity_zero_depth.y != 0.0f)
			rb->physics_angular_damping.y = rb->physics_angular_damping.y +
				CLAMP(rb->physics_angular_damping.y, -physics_max_slide_damping, physics_max_slide_damping);
	}
	in_water = 0;
	if (rb->en && rb->en->type == ENTITY_TYPE_CAR && ((CAR_ENTITY *)rb->en->data)->control_type != CONTROL_TYPE_AI)
		in_water = 1;
	if (in_water)
	{
		int loop;

		for (loop = 0; loop < rb->number_of_collision_points; loop++)
		{
			if (rb->collision_points[loop].do_terrain_check)
			{
				VECTOR down;

				switch (get_database_track_surface_info_data(rb->collision_points[loop].surface_type)->type)
				{
					case TRACK_SURFACE_TYPE_SEA_BED_PACIFIC:
					case TRACK_SURFACE_TYPE_SEA_SHORE_PACIFIC:
						if (rb->type != RIGID_BODY_TYPE_CAR || loop <= 1)
						{
							VECTOR_SUBTRACT(offset, rb->collision_points[loop].world_position, rb->world_centre_of_gravity);
							vector_xyz_cross_product_function(&rotation, &offset, &rb->world_angular_velocity_zero_depth);
							VECTOR_ADD(velocity, rb->body_data->velocity_cm[0], rotation);
							VECTOR_SET(down, 0.0f, -1.0f, 0.0f, 0.0f);
							vector_xyz_cross_product_function(&rotation, &rb->collision_points[loop].terrain_normal, &down);
							vector_xyz_cross_product_function(&direction, &rotation, &rb->collision_points[loop].terrain_normal);
							vector_xyz_safe_normalise_function(&direction, &direction);
							direction.x = -direction.x;
							direction.y = -direction.y;
							direction.z = -direction.z;
							direction.w = -direction.w;
							force = physics_sea_speed - vector_xyz_dot_product_function(&velocity, &direction);
							force *= rb->mass;
							add_dynamic_force(&rb->collision_points[loop].world_position, &direction, force, PHYSICS_FORCE_GAMEPLAY, rb);
						}
						break;
					case TRACK_SURFACE_TYPE_STREAM_PACIFIC:
						VECTOR_SUBTRACT(offset, rb->collision_points[loop].world_position, rb->world_centre_of_gravity);
						vector_xyz_cross_product_function(&rotation, &offset, &rb->world_angular_velocity_zero_depth);
						VECTOR_ADD(velocity, rb->body_data->velocity_cm[0], rotation);
						VECTOR_SET(down, 0.0f, -1.0f, 0.0f, 0.0f);
						vector_xyz_cross_product_function(&rotation, &rb->collision_points[loop].terrain_normal, &down);
						vector_xyz_cross_product_function(&direction, &rotation, &rb->collision_points[loop].terrain_normal);
						vector_xyz_safe_normalise_function(&direction, &direction);
						force = physics_stream_speed - vector_xyz_dot_product_function(&velocity, &direction);
						force = force * physics_stream_strength * rb->mass;
						add_dynamic_force(&rb->collision_points[loop].world_position, &direction, force, PHYSICS_FORCE_GAMEPLAY, rb);
						break;
					case TRACK_SURFACE_TYPE_STREAM_FAST_PACIFIC:
						if (rb->type != RIGID_BODY_TYPE_CAR || loop <= 1)
						{
							VECTOR_SUBTRACT(offset, rb->collision_points[loop].world_position, rb->world_centre_of_gravity);
							vector_xyz_cross_product_function(&rotation, &offset, &rb->world_angular_velocity_zero_depth);
							VECTOR_ADD(velocity, rb->body_data->velocity_cm[0], rotation);
							VECTOR_SET(down, 0.0f, -1.0f, 0.0f, 0.0f);
							vector_xyz_cross_product_function(&rotation, &rb->collision_points[loop].terrain_normal, &down);
							vector_xyz_cross_product_function(&direction, &rotation, &rb->collision_points[loop].terrain_normal);
							vector_xyz_safe_normalise_function(&direction, &direction);
							force = physics_fast_stream_speed - vector_xyz_dot_product_function(&velocity, &direction);
							force = force * physics_fast_stream_strength * rb->mass;
							add_dynamic_force(&rb->collision_points[loop].world_position, &direction, force, PHYSICS_FORCE_GAMEPLAY, rb);
						}
						break;
				}
			}
		}
	}
}

/* Gravity, and what the springs carry. */
// FUNCTION: 0x4fe480
void apply_forces(RIGID_BODY *rb)
{
	VECTOR position;
	VECTOR direction;
	VECTOR application_point;
	int loop;
	float total_spring_force;
	float spring_damping;
	float cosine;

	VECTOR_COPY(position, rb->world_centre_of_gravity);
	VECTOR_SET(direction, 0.0f, -1.0f, 0.0f, 0.0f);
	add_dynamic_force(&position, &direction, physics_gravity * rb->mass, PHYSICS_FORCE_GRAVITY, rb);
	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
		{
			float spring_tension;

			spring_tension = rb->collision_points[loop].wheel_data->spring_tension[0];
			spring_damping = rb->collision_points[loop].wheel_data->spring_damping[0];
			total_spring_force = spring_damping + spring_tension;
			if (rb->collision_points[loop].terrain_collision || total_spring_force < 0.0f)
			{
				VECTOR_COPY(application_point, rb->collision_points[loop].position[0]);
				application_point.x = rb->collision_points[loop].wheel_data->original_position.x;
				multiply_3d_matrix_vector(&application_point, &rb->body_data->attitude[0], &application_point);
				cosine = vector_xyz_dot_product_function(&rb->attitude->yv, &rb->collision_points[loop].terrain_normal);
				add_dynamic_force(&application_point, &rb->attitude->yv, cosine * total_spring_force, PHYSICS_FORCE_SPRING_TENSION, rb);
			}
		}
	}
}

/* Pushes a body at a point, given relative to its position. */
// FUNCTION: 0x4fe5c0
void add_dynamic_force(VECTOR *position, VECTOR *direction, float force, int type, RIGID_BODY *rb)
{
	VECTOR torque;
	VECTOR force_direction;
	VECTOR application_point;

	VECTOR_SUBTRACT(application_point, *position, rb->world_centre_of_gravity);
	application_point.w = 0.0f;
	VECTOR_COPY(force_direction, *direction);
	force_direction.w = 0.0f;
	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		VECTOR_ADD_SCALED(rb->body_data->linear_force[0], force_direction, force);
		vector_xyz_cross_product_function(&torque, &force_direction, &application_point);
		VECTOR_ADD_SCALED(rb->body_data->torque[0], torque, force);
	}
	else
	{
		VECTOR_ADD_SCALED(rb->simple_body_data->linear_force, force_direction, force);
		vector_xyz_cross_product_function(&torque, &force_direction, &application_point);
		VECTOR_ADD_SCALED(rb->simple_body_data->torque, torque, force);
	}
}

/* Slows a body down: forces against its velocity and its rotation. */
// FUNCTION: 0x4fe790
void resolve_forces(RIGID_BODY *rb, int target_index, int source_index)
{
	VECTOR damping_vector;

	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		VECTOR_SCALE_ADD(rb->body_data->linear_force[target_index], rb->body_data->velocity_cm[source_index], -(rb->physics_linear_damping * rb->mass),
			rb->body_data->linear_force[target_index]);
		VECTOR_SCALE(damping_vector, rb->physics_angular_damping, rb->mass);
		VECTOR_MULTIPLY(damping_vector, damping_vector, rb->world_angular_velocity_zero_depth);
		VECTOR_SUBTRACT(rb->body_data->torque[target_index], rb->body_data->torque[target_index], damping_vector);
	}
	else
	{
		VECTOR_SCALE_ADD(rb->simple_body_data->linear_force, rb->simple_body_data->velocity_cm, -(rb->physics_linear_damping * rb->mass),
			rb->simple_body_data->linear_force);
		VECTOR_SCALE(damping_vector, rb->physics_angular_damping, rb->mass);
		VECTOR_MULTIPLY(damping_vector, damping_vector, rb->world_angular_velocity_zero_depth);
		VECTOR_SUBTRACT(rb->simple_body_data->torque, rb->simple_body_data->torque, damping_vector);
	}
}

/* One step of a car: from the values of initial_index with the slopes of source_index to target_index. */
// FUNCTION: 0x4fea10
void euler_integrator(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time)
{
	VIEWPOINT *target_attitude;
	VIEWPOINT *source_attitude;
	VIEWPOINT *initial_attitude;
	VIEWPOINT skew_angular;
	VECTOR torque;
	VECTOR x_axis;
	VECTOR y_axis;
	VECTOR z_axis;
	VECTOR momentum;
	BODY_DATA *body_data = rb->body_data;

	target_attitude = &body_data->attitude[target_index];
	source_attitude = &body_data->attitude[source_index];
	initial_attitude = &body_data->attitude[initial_index];
	VECTOR_SCALE(body_data->acceleration_cm[source_index], body_data->linear_force[source_index], rb->inverse_mass);
	VECTOR_SCALE_ADD(body_data->velocity_cm[target_index], body_data->acceleration_cm[source_index], delta_time, body_data->velocity_cm[initial_index]);
	VECTOR_SCALE_ADD(body_data->position_cm[target_index], body_data->velocity_cm[source_index], delta_time, body_data->position_cm[initial_index]);
	get_3d_skew_matrix(&skew_angular, &body_data->angular_velocity[source_index]);
	multiply_3d_matrix_matrix(&body_data->delta_attitude[target_index], &skew_angular, source_attitude);
	VECTOR_SCALE_ADD(x_axis, body_data->delta_attitude[target_index].xv, delta_time, initial_attitude->xv);
	VECTOR_SCALE_ADD(y_axis, body_data->delta_attitude[target_index].yv, delta_time, initial_attitude->yv);
	VECTOR_SCALE_ADD(z_axis, body_data->delta_attitude[target_index].zv, delta_time, initial_attitude->zv);
	x_axis.w = 0.0f;
	y_axis.w = 0.0f;
	z_axis.w = 0.0f;
	VECTOR_COPY(target_attitude->xv, x_axis);
	VECTOR_COPY(target_attitude->yv, y_axis);
	VECTOR_COPY(target_attitude->zv, z_axis);
	multiply_3d_transpose_matrix_vector(&torque, &body_data->attitude[source_index], &body_data->torque[source_index]);
	VECTOR_SCALE_ADD(momentum, torque, delta_time, body_data->angular_momentum[initial_index]);
	momentum.w = 0.0f;
	VECTOR_COPY(body_data->angular_momentum[target_index], momentum);
}

/* The same for a body without depths, moved in one step. */
// FUNCTION: 0x4fed50
void euler_integrator_simple(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time)
{
	VECTOR x_axis;
	VECTOR torque;
	VECTOR momentum;
	VIEWPOINT skew_angular;
	VECTOR z_axis;
	VECTOR y_axis;
	SIMPLE_BODY_DATA *body_data = rb->simple_body_data;

	VECTOR_SCALE(body_data->acceleration_cm, body_data->linear_force, rb->inverse_mass);
	VECTOR_ADD_SCALED(body_data->velocity_cm, body_data->acceleration_cm, delta_time);
	VECTOR_ADD_SCALED(body_data->position_cm, body_data->velocity_cm, delta_time);
	get_3d_skew_matrix(&skew_angular, &body_data->angular_velocity);
	multiply_3d_matrix_matrix(&body_data->delta_attitude, &skew_angular, &body_data->attitude);
	VECTOR_SCALE_ADD(x_axis, body_data->delta_attitude.xv, delta_time, body_data->attitude.xv);
	VECTOR_SCALE_ADD(y_axis, body_data->delta_attitude.yv, delta_time, body_data->attitude.yv);
	VECTOR_SCALE_ADD(z_axis, body_data->delta_attitude.zv, delta_time, body_data->attitude.zv);
	x_axis.w = 0.0f;
	y_axis.w = 0.0f;
	z_axis.w = 0.0f;
	VECTOR_COPY(body_data->attitude.xv, x_axis);
	VECTOR_COPY(body_data->attitude.yv, y_axis);
	VECTOR_COPY(body_data->attitude.zv, z_axis);
	multiply_3d_transpose_matrix_vector(&torque, &body_data->attitude, &body_data->torque);
	VECTOR_SCALE_ADD(momentum, torque, delta_time, body_data->angular_momentum);
	momentum.w = 0.0f;
	VECTOR_COPY(body_data->angular_momentum, momentum);
}

/* The suspension of a car: two estimates of a spring's force after a third of the step, and their average. */
// FUNCTION: 0x4ff000
void integrate_springs(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time)
{
	float min_extension;
	float new_y;
	float third_delta_time;
	PHYSICS_DATA *physics_data = PHYSICS_DATA_PTR(rb->id);
	float new_acceleration;
	DATABASE_SETUP *car_setup_data = physics_data->car_setup_data;
	int wheel_loop;

	third_delta_time = delta_time * 0.333f;
	for (wheel_loop = 0; wheel_loop < NUMBER_OF_WHEELS; wheel_loop++)
	{
		float position;
		VECTOR new_position;
		int axel_type = AXEL_TYPE(wheel_loop);
		float velocity;
		float tension;
		DATABASE_TYRE *tyre_data = physics_data->tyre_data[wheel_loop];
		float max_extension;
		float damping;
		float new_velocity;
		float acceleration;

		/* source uncertain: nothing uses these two, but FR2 has both locals and they move the end of the compiler's block to the right place */
		min_extension = SETUP(car_setup_data->suspension_min_extension, axel_type) + tyre_data->radius * 2.0f;
		max_extension = SETUP(car_setup_data->suspension_max_extension, axel_type) + tyre_data->radius * 2.0f;
		acceleration = -rb->collision_points[wheel_loop].wheel_data->spring_tension[initial_index];
		acceleration -= rb->collision_points[wheel_loop].wheel_data->spring_damping[initial_index];
		acceleration *= tyre_data->one_over_mass;
		velocity = rb->collision_points[wheel_loop].wheel_data->spring_velocity[initial_index] + acceleration * third_delta_time;
		position = velocity * third_delta_time;
		tension = -((rb->collision_points[wheel_loop].wheel_data->spring_extension[source_index] + position) *
			SETUP(car_setup_data->suspension_moe, axel_type)) * SETUP(car_setup_data->suspension_natural_length_reciprocal, axel_type);
		damping = SETUP(car_setup_data->suspension_damping, axel_type) * velocity;
		rb->collision_points[wheel_loop].wheel_data->spring_tension[source_index] = tension;
		rb->collision_points[wheel_loop].wheel_data->spring_damping[source_index] = damping;
		acceleration = -tension;
		acceleration -= damping;
		acceleration *= tyre_data->one_over_mass;
		velocity = acceleration * third_delta_time + velocity;
		position = velocity * third_delta_time + position;
		tension = -((rb->collision_points[wheel_loop].wheel_data->spring_extension[source_index] + position) *
			SETUP(car_setup_data->suspension_moe, axel_type)) * SETUP(car_setup_data->suspension_natural_length_reciprocal, axel_type);
		damping = SETUP(car_setup_data->suspension_damping, axel_type) * velocity;
		rb->collision_points[wheel_loop].wheel_data->spring_tension[source_index] += tension;
		rb->collision_points[wheel_loop].wheel_data->spring_damping[source_index] += damping;
		rb->collision_points[wheel_loop].wheel_data->spring_tension[source_index] *= 0.5f;
		rb->collision_points[wheel_loop].wheel_data->spring_damping[source_index] *= 0.5f;
		new_acceleration = (-rb->collision_points[wheel_loop].wheel_data->spring_tension[source_index] -
			rb->collision_points[wheel_loop].wheel_data->spring_damping[source_index]) * tyre_data->one_over_mass;
		rb->collision_points[wheel_loop].wheel_data->spring_acceleration[source_index] = new_acceleration;
		new_velocity = new_acceleration * delta_time + rb->collision_points[wheel_loop].wheel_data->spring_velocity[initial_index];
		new_y = rb->collision_points[wheel_loop].wheel_data->spring_velocity[source_index] * delta_time +
			rb->collision_points[wheel_loop].position[initial_index].y;
		VECTOR_SET(new_position, rb->collision_points[wheel_loop].position[target_index].x, new_y,
			rb->collision_points[wheel_loop].position[target_index].z, 0.0f);
		VECTOR_COPY(rb->collision_points[wheel_loop].position[target_index], new_position);
		rb->collision_points[wheel_loop].wheel_data->spring_velocity[target_index] = new_velocity;
	}
}

/* Moves a car by one step, with the fourth-order Runge-Kutta method. */
// FUNCTION: 0x4ff300
void integrate_quantities(RIGID_BODY *rb, float delta_time)
{
	VECTOR translation;
	VECTOR angular_momentum;
	float sixth_delta_time;
	BODY_DATA *body_data;
	VECTOR translation2;
	float half_delta_time;
	int loop;

	half_delta_time = delta_time * 0.5f;
	sixth_delta_time = delta_time * (1.0f / 6.0f);
	body_data = rb->body_data;
	VECTOR_COPY(translation, rb->world_centre_of_gravity);
	apply_forces(rb);
	calculate_spring_forces(rb, 0, 0, 1, half_delta_time);
	for (loop = 1; loop < NUMBER_OF_DEPTHS; loop++)
	{
		VECTOR_COPY(body_data->linear_force[loop], body_data->linear_force[0]);
		VECTOR_COPY(body_data->torque[loop], body_data->torque[0]);
	}
	resolve_forces(rb, 0, 0);
	integrate_springs(rb, 0, 0, 1, half_delta_time);
	euler_integrator(rb, 0, 0, 1, half_delta_time);
	calculate_inverse_world_inertia_tensor(rb, 1, 0, &body_data->attitude[1]);
	calculate_spring_forces(rb, 0, 1, 2, half_delta_time);
	resolve_forces(rb, 1, 1);
	integrate_springs(rb, 0, 1, 2, half_delta_time);
	euler_integrator(rb, 0, 1, 2, half_delta_time);
	calculate_inverse_world_inertia_tensor(rb, 2, 0, &body_data->attitude[2]);
	calculate_spring_forces(rb, 0, 2, 3, delta_time);
	resolve_forces(rb, 2, 2);
	integrate_springs(rb, 0, 2, 3, delta_time);
	euler_integrator(rb, 0, 2, 3, delta_time);
	calculate_inverse_world_inertia_tensor(rb, 3, 0, &body_data->attitude[3]);
	calculate_spring_forces(rb, 0, 3, 4, delta_time);
	resolve_forces(rb, 3, 3);
	integrate_springs(rb, 0, 3, 4, delta_time);
	euler_integrator(rb, 0, 3, 4, delta_time);
	calculate_inverse_world_inertia_tensor(rb, 4, 0, &body_data->attitude[4]);
	rb->next_free_force = 0;
	integrate_vector(&body_data->velocity_cm[0], &body_data->acceleration_cm[0], &body_data->acceleration_cm[1], &body_data->acceleration_cm[2],
		&body_data->acceleration_cm[3], sixth_delta_time);
	VECTOR_SET(rb->delta_velocity_cm, 0.0f, 0.0f, 0.0f, 0.0f);
	integrate_vector(&rb->delta_velocity_cm, &body_data->velocity_cm[0], &body_data->velocity_cm[1], &body_data->velocity_cm[2], &body_data->velocity_cm[3],
		sixth_delta_time);
	if (get_gameflow_race_state() == RACE_STATE_TYPE_READY && !get_attract_mode_running())
	{
		rb->delta_velocity_cm.x = 0.0f;
		rb->delta_velocity_cm.z = 0.0f;
	}
	if (get_gameflow_race_state() != RACE_STATE_TYPE_WAITING_TO_START)
		VECTOR_ADD(body_data->position_cm[0], body_data->position_cm[0], rb->delta_velocity_cm);
	else
	{
		rb->collision_points[0].wheel_data->rpm = 0.0f;
		rb->collision_points[1].wheel_data->rpm = 0.0f;
		rb->collision_points[2].wheel_data->rpm = 0.0f;
		rb->collision_points[3].wheel_data->rpm = 0.0f;
	}
	body_data->position_cm[0].w = 0.0f;
	{
		VIEWPOINT *source4;
		VIEWPOINT *source1;
		VIEWPOINT *source2;
		VIEWPOINT *source3;

		source1 = &body_data->delta_attitude[1];
		source2 = &body_data->delta_attitude[2];
		source3 = &body_data->delta_attitude[3];
		source4 = &body_data->delta_attitude[4];
		integrate_vector(&body_data->attitude[0].xv, &source1->xv, &source2->xv, &source3->xv, &source4->xv, sixth_delta_time);
		integrate_vector(&body_data->attitude[0].yv, &source1->yv, &source2->yv, &source3->yv, &source4->yv, sixth_delta_time);
		integrate_vector(&body_data->attitude[0].zv, &source1->zv, &source2->zv, &source3->zv, &source4->zv, sixth_delta_time);
	}
	multiply_3d_matrix_vector(&angular_momentum, &body_data->attitude[0], &body_data->angular_momentum[0]);
	integrate_vector(&angular_momentum, &body_data->torque[0], &body_data->torque[1], &body_data->torque[2], &body_data->torque[3], sixth_delta_time);
	multiply_3d_transpose_matrix_vector(&body_data->angular_momentum[0], &body_data->attitude[0], &angular_momentum);
	body_data->angular_momentum[0].w = 0.0f;
	orthonormalize_3d_matrix(&body_data->attitude[0]);
	calculate_inverse_world_inertia_tensor(rb, 0, 0, &body_data->attitude[0]);
	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		DATABASE_TYRE *tyre_data;
		float max_correction;
		int spring_stopped;
		float max_position;

		spring_stopped = 0;
		max_correction = 0.0f;
		for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
		{
			float position = rb->collision_points[loop].position[0].y;
			float correction;
			float min_position;
			DATABASE_SETUP *car_setup_data;
			int axel_type;

			integrate_value(&position, rb->collision_points[loop].wheel_data->spring_velocity[0], rb->collision_points[loop].wheel_data->spring_velocity[1],
				rb->collision_points[loop].wheel_data->spring_velocity[2], rb->collision_points[loop].wheel_data->spring_velocity[3], sixth_delta_time);
			integrate_value(&rb->collision_points[loop].wheel_data->spring_velocity[0], rb->collision_points[loop].wheel_data->spring_acceleration[0],
				rb->collision_points[loop].wheel_data->spring_acceleration[1], rb->collision_points[loop].wheel_data->spring_acceleration[2],
				rb->collision_points[loop].wheel_data->spring_acceleration[3], sixth_delta_time);
			car_setup_data = car_states[rb->id].car_setup_data;
			tyre_data = car_states[rb->id].tyre_data[loop];
			axel_type = AXEL_TYPE(loop);
			max_position = SETUP(car_setup_data->suspension_min_extension, axel_type) + tyre_data->radius * 2.0f;
			min_position = SETUP(car_setup_data->suspension_max_extension, axel_type) + tyre_data->radius * 2.0f;
			correction = 0.0f;
			if (position > max_position)
			{
				correction = position - max_position;
				if ((float)fabs(correction) > physics_spring_stop_tolerance)
					spring_stopped = 1;
			}
			if (correction > 0.0f)
			{
				correction *= rb->attitude->yv.y;
				if (rb->attitude->yv.y < 0.8f)
					correction = 0.0f;
				max_correction = MAX(max_correction, correction);
			}
			position = CLAMP(position, min_position, max_position);
			rb->collision_points[loop].position[0].y = position;
			rb->collision_points[loop].position[0].w = 0.0f;
		}
		VECTOR_SCALE_ADD(*rb->position, rb->attitude->yv, max_correction, *rb->position);
		if (spring_stopped)
			start_car_vibration(rb);
	}
	VECTOR_SET(translation2, 0.0f, 0.0f, 0.0f, 0.0f);
	multiply_3d_matrix_vector(&translation2, &body_data->attitude[0], &rb->centre_of_gravity);
	VECTOR_ADD(body_data->position_cm[0], body_data->position_cm[0], translation);
	VECTOR_SUBTRACT(body_data->position_cm[0], body_data->position_cm[0], translation2);
}

// FUNCTION: 0x4ffa40
void integrate_quantities_simple(RIGID_BODY *rb, float delta_time)
{
	SIMPLE_BODY_DATA *body_data = rb->simple_body_data;
	VECTOR translation;
	VECTOR translation2;

	VECTOR_COPY(translation, rb->world_centre_of_gravity);
	apply_forces(rb);
	resolve_forces(rb, 0, 0);
	euler_integrator_simple(rb, 0, 0, 0, delta_time);
	rb->next_free_force = 0;
	VECTOR_COPY(rb->delta_velocity_cm, body_data->velocity_cm);
	orthonormalize_3d_matrix(&body_data->attitude);
	calculate_inverse_world_inertia_tensor(rb, 0, 0, &body_data->attitude);
	VECTOR_SET(translation2, 0.0f, 0.0f, 0.0f, 0.0f);
	multiply_3d_matrix_vector(&translation2, &body_data->attitude, &rb->centre_of_gravity);
	VECTOR_ADD(body_data->position_cm, body_data->position_cm, translation);
	VECTOR_SUBTRACT(body_data->position_cm, body_data->position_cm, translation2);
}

// FUNCTION: 0x4ffb80
void calculate_inverse_world_inertia_tensor(RIGID_BODY *rb, int target_index, int initial_index, VIEWPOINT *attitude)
{
	VIEWPOINT result;

	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		multiply_3d_matrix_matrix(&result, &rb->body_data->inverse_body_inertia_tensor, attitude);
		multiply_3d_matrix_transpose_matrix(&rb->body_data->inverse_world_inertia_tensor[target_index], attitude, &result);
		multiply_3d_matrix_vector(&rb->body_data->angular_velocity[target_index], &rb->body_data->inverse_world_inertia_tensor[initial_index],
			&rb->body_data->angular_momentum[target_index]);
	}
	else
	{
		multiply_3d_matrix_matrix(&result, &rb->simple_body_data->inverse_body_inertia_tensor, attitude);
		multiply_3d_matrix_transpose_matrix(&rb->simple_body_data->inverse_world_inertia_tensor, attitude, &result);
		multiply_3d_matrix_vector(&rb->simple_body_data->angular_velocity, &rb->simple_body_data->inverse_world_inertia_tensor,
			&rb->simple_body_data->angular_momentum);
	}
}

/* The grip of a tyre: what it can hold (from its load, its surface and the car's speed) against what it takes to follow the wheel. */
/* source uncertain (docs/uncertain-matches.md): every limit and sign down to min_long_force is written with if and a named result */
// FUNCTION: 0x4ffc40
void calculate_friction(RIGID_BODY *rb, COLLISION_POINT *collision_point)
{
	float cosine_limited;
	float dynamic_combined_slip_angle;
	float fade_limited;
	float rpm_ratio_result;
	float z_sign;
	float static_combined_slip_angle;
	float dynamic_raw_slip_angle;
	VECTOR dynamic_model_total_force;
	float dynamic_raw_slip_ratio;
	VECTOR body_velocity;
	PHYSICS_DATA *physics_data;
	float delay_result;
	float static_combined_slip_ratio;
	float dynamic_slip_angle;
	float forward_velocity;
	float static_raw_slip_angle;
	float fade_value;
	float z_fmax;
	float static_raw_slip_ratio;
	float angular_velocity;
	VECTOR static_model_total_force;
	float mass;
	float long_force_result;
	float dynamic_slip_ratio;
	float min_force_result;
	DATABASE_SETUP *car_setup_data;
	float slip_ratio_limited;
	float slip_cosine;
	float fade_result;
	float x_sign_result;
	float normalised_velocity_magnitude;
	float dynamic_combined_slip_ratio;
	DATABASE_TYRE *tyre_data;
	float x_sign;
	VECTOR model_total_force;
	float slip_ratio_result;
	VECTOR static_actual_applied_force;
	float static_slip_ratio;
	float cosine_result;
	float static_slip_angle;
	VECTOR cross_result;
	VECTOR world_force;
	VECTOR normalised_velocity;
	float x_fmax_result;
	float rpm_ratio_limited;
	float x_fmax;

	static_slip_angle = 0.0f;
	static_slip_ratio = 0.0f;
	static_raw_slip_ratio = 0.0f;
	static_raw_slip_angle = 0.0f;
	static_combined_slip_ratio = 0.0f;
	VECTOR_SET(static_model_total_force, 0.0f, 0.0f, 0.0f, 0.0f);
	static_combined_slip_angle = 0.0f;
	physics_data = PHYSICS_DATA_PTR(rb->id);
	tyre_data = physics_data->tyre_data[collision_point->id];
	car_setup_data = physics_data->car_setup_data;
	VECTOR_SET(model_total_force, 0.0f, 0.0f, 0.0f, 0.0f);
	if (collision_point->id <= 1)
		get_3d_transformation_matrix_from_face_normal_and_heading_function(&collision_point->wheel_data->world_friction_attitude,
			&collision_point->terrain_normal, collision_point->wheel_data->wheel_heading + rb->heading);
	else
	{
		VECTOR_COPY(collision_point->wheel_data->world_friction_attitude.yv, collision_point->terrain_normal);
		VECTOR_COPY(collision_point->wheel_data->world_friction_attitude.zv, rb->body_data->attitude[0].zv);
		vector_xyz_cross_product_function(&collision_point->wheel_data->world_friction_attitude.xv,
			&collision_point->wheel_data->world_friction_attitude.yv, &collision_point->wheel_data->world_friction_attitude.zv);
		vector_xyz_cross_product_function(&collision_point->wheel_data->world_friction_attitude.zv,
			&collision_point->wheel_data->world_friction_attitude.xv, &collision_point->wheel_data->world_friction_attitude.yv);
	}
	collision_point->wheel_data->world_friction_attitude.position.w = 0.0f;
	mass = collision_point->wheel_data->spring_tension[0] * one_over_physics_gravity;
	mass += tyre_data->mass;
	if (mass <= 0.0f)
	{
		collision_point->wheel_data->friction_max = 0.0f;
		collision_point->wheel_data->slip_ratio = 0.0f;
		collision_point->wheel_data->slip_angle = 1.0f;
		collision_point->wheel_data->raw_slip_angle = 1.0f;
		collision_point->wheel_data->lateral_wheel_slip_angle = 1.0f;
		collision_point->wheel_data->longitudinal_wheel_slip_ratio = 1.0f;
		VECTOR_SET(collision_point->wheel_data->actual_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
		VECTOR_SET(collision_point->wheel_data->dynamic_actual_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
	}
	else
	{
		vector_xyz_cross_product_function(&cross_result, &collision_point->world_position, &rb->world_angular_velocity_zero_depth);
		VECTOR_ADD(body_velocity, rb->body_data->velocity_cm[0], cross_result);
		VECTOR_COPY(normalised_velocity, body_velocity);
		normalised_velocity_magnitude = vector_xyz_magnitude(&normalised_velocity);
		if (normalised_velocity_magnitude > 0.0f)
			vector_xyz_normalise_given_magnitude_function(&normalised_velocity, &normalised_velocity, normalised_velocity_magnitude);
		angular_velocity = collision_point->wheel_data->rpm * (1.0f / 60.0f) * tyre_data->radius * TWO_PI;
		forward_velocity = vector_xyz_dot_product_function(&body_velocity, &collision_point->wheel_data->world_friction_attitude.zv);
		if (forward_velocity != 0.0f)
			collision_point->wheel_data->slip_ratio = (1.0f - (float)fabs(angular_velocity / forward_velocity)) * 100.0f;
		else
			collision_point->wheel_data->slip_ratio = 20.0f;
		z_sign = 1.0f;
		if (angular_velocity > forward_velocity)
			z_sign = -1.0f;
		collision_point->wheel_data->slip_ratio = (float)fabs(collision_point->wheel_data->slip_ratio);
		if (collision_point->wheel_data->slip_ratio < 0.0f)
			slip_ratio_result = 0.0f;
		else
		{
			if (collision_point->wheel_data->slip_ratio > 100.0f)
				slip_ratio_limited = 100.0f;
			else
				slip_ratio_limited = collision_point->wheel_data->slip_ratio;
			slip_ratio_result = slip_ratio_limited;
		}
		collision_point->wheel_data->slip_ratio = slip_ratio_result;
		collision_point->wheel_data->friction_max = calculate_tyre_friction_max(rb, collision_point, mass);
		x_fmax = collision_point->wheel_data->friction_max;
		if (collision_point->wheel_data->magic_grip_number > 0.0f)
			z_fmax = x_fmax / collision_point->wheel_data->magic_grip_number * tyre_data->road_magic_grip_number;
		else
			z_fmax = x_fmax;
		if (rb->en->type == ENTITY_TYPE_CAR)
		{
			CAR_ENTITY *raw = rb->en->data;

			if (((CAR_MODEL *)raw->car_model)->nitro > 0.0f)
			{
				z_fmax *= 2.0f;
				x_fmax *= 1.25f;
				if (raw->control_type == CONTROL_TYPE_AI)
					x_fmax *= 1.5f;
				else
					x_fmax *= 1.25f;
			}
		}
		/* below walking pace the force fades to one that stops the car */
		fade_value = normalised_velocity_magnitude * 0.4f;
		fade_value *= fade_value;
		fade_value *= fade_value;
		VECTOR_SET(static_actual_applied_force, 0.0f, 0.0f, 0.0f, 0.0f);
		if (fade_value < 0.0f)
			fade_result = 0.0f;
		else
		{
			if (fade_value > 1.0f)
				fade_limited = 1.0f;
			else
				fade_limited = fade_value;
			fade_result = fade_limited;
		}
		fade_value = fade_result;
		slip_cosine = vector_xyz_dot_product_function(&collision_point->wheel_data->world_friction_attitude.zv, &normalised_velocity);
		if (vector_xyz_dot_product_function(&collision_point->wheel_data->world_friction_attitude.xv, &normalised_velocity) >= 0.0f)
			x_sign_result = 1.0f;
		else
			x_sign_result = -1.0f;
		x_sign = x_sign_result;
		slip_cosine = (float)fabs(slip_cosine);
		if (slip_cosine < 0.0f)
			cosine_result = 0.0f;
		else
		{
			if (slip_cosine > 1.0f)
				cosine_limited = 1.0f;
			else
				cosine_limited = slip_cosine;
			cosine_result = cosine_limited;
		}
		dynamic_raw_slip_angle = cosine_result;
		dynamic_slip_angle = (float)acos(dynamic_raw_slip_angle);
		dynamic_raw_slip_angle *= x_sign;
		dynamic_slip_ratio = collision_point->wheel_data->slip_ratio;
		dynamic_raw_slip_ratio = z_sign * dynamic_slip_ratio;
		dynamic_combined_slip_ratio = get_longitudinal_combined_value(dynamic_slip_ratio, dynamic_slip_angle, physics_data->tyre_data[collision_point->id]);
		dynamic_combined_slip_angle = get_lateral_combined_value(dynamic_slip_ratio, dynamic_slip_angle, physics_data->tyre_data[collision_point->id]);
		dynamic_model_total_force.x = dynamic_combined_slip_angle * x_sign * x_fmax;
		dynamic_model_total_force.y = 0.0f;
		dynamic_model_total_force.z = dynamic_combined_slip_ratio * z_sign * z_fmax;
		dynamic_model_total_force.w = 0.0f;
		if (fabs(collision_point->wheel_data->rpm) > 60.0 && car_setup_data->relaxation_length != 0.0f)
		{
			float delay;
			float actual_applied_force_x;
			float model_total_force_x;

			/* the side force follows the wheel only after it has rolled some way */
			model_total_force_x = dynamic_model_total_force.x;
			actual_applied_force_x = collision_point->wheel_data->dynamic_actual_applied_force.x;
			delay = (float)fabs(collision_point->wheel_data->delta_wheel_angle * (1.0f / TWO_PI) * car_setup_data->relaxation_length);
			if (fabs(model_total_force_x) < fabs(actual_applied_force_x))
				delay *= 5.0f;
			if (delay < 1.0f)
				delay_result = delay;
			else
				delay_result = 1.0f;
			actual_applied_force_x += (model_total_force_x - actual_applied_force_x) * delay_result;
			collision_point->wheel_data->dynamic_actual_applied_force.x = actual_applied_force_x;
			dynamic_model_total_force.x = actual_applied_force_x;
		}
		else
			collision_point->wheel_data->dynamic_actual_applied_force.x = model_total_force.x;
		if (fade_value < 1.0f)
		{
			float static_z_fmax;
			float force;

			static_z_fmax = angular_velocity - forward_velocity;
			static_z_fmax = (float)fabs(static_z_fmax);
			static_z_fmax *= one_over_rigid_body_delta_time;
			static_slip_ratio = collision_point->wheel_data->slip_ratio;
			static_raw_slip_ratio = z_sign * static_slip_ratio;
			static_raw_slip_angle = 0.0f;
			static_slip_angle = 0.0f;
			static_combined_slip_angle = 0.0f;
			static_z_fmax *= rb->mass;
			static_combined_slip_ratio = get_longitudinal_combined_value(static_slip_ratio, 0.0f, physics_data->tyre_data[collision_point->id]);
			force = vector_xyz_dot_product_function(&body_velocity, &collision_point->wheel_data->world_friction_attitude.xv) * one_over_rigid_body_delta_time *
				rb->mass * 0.25f;
			static_model_total_force.x = force;
			static_model_total_force.y = 0.0f;
			static_model_total_force.z = static_combined_slip_ratio * z_sign * static_z_fmax;
			static_model_total_force.w = 0.0f;
			static_actual_applied_force.x = force;
		}
		collision_point->wheel_data->x_fmax = get_lateral_combined_value(collision_point->wheel_data->slip_ratio, RAD(14.0f),
			physics_data->tyre_data[collision_point->id]) * x_fmax;
		collision_point->wheel_data->z_fmax = get_longitudinal_combined_value(14.0f, dynamic_slip_angle, physics_data->tyre_data[collision_point->id]) * z_fmax;
		if (fade_value >= 1.0f)
		{
			VECTOR_COPY(model_total_force, dynamic_model_total_force);
			VECTOR_COPY(collision_point->wheel_data->actual_applied_force, collision_point->wheel_data->dynamic_actual_applied_force);
			collision_point->wheel_data->lateral_wheel_slip_angle = dynamic_combined_slip_angle;
			collision_point->wheel_data->longitudinal_wheel_slip_ratio = dynamic_combined_slip_ratio;
			collision_point->wheel_data->raw_slip_angle = dynamic_raw_slip_angle;
			collision_point->wheel_data->slip_angle = dynamic_slip_angle;
			collision_point->wheel_data->slip_ratio = dynamic_slip_ratio;
			collision_point->wheel_data->raw_slip_ratio = dynamic_raw_slip_ratio;
		}
		else
		{
			vector_xyzw_interpolate_function(&model_total_force, &static_model_total_force, &dynamic_model_total_force, fade_value);
			vector_xyzw_interpolate_function(&collision_point->wheel_data->actual_applied_force, &static_actual_applied_force,
				&collision_point->wheel_data->dynamic_actual_applied_force, fade_value);
			collision_point->wheel_data->lateral_wheel_slip_angle = (dynamic_combined_slip_angle - static_combined_slip_angle) * fade_value +
				static_combined_slip_angle;
			collision_point->wheel_data->longitudinal_wheel_slip_ratio = (dynamic_combined_slip_ratio - static_combined_slip_ratio) * fade_value +
				static_combined_slip_ratio;
			collision_point->wheel_data->raw_slip_angle = (dynamic_raw_slip_angle - static_raw_slip_angle) * fade_value + static_raw_slip_angle;
			collision_point->wheel_data->slip_angle = (dynamic_slip_angle - static_slip_angle) * fade_value + static_slip_angle;
			collision_point->wheel_data->slip_ratio = (dynamic_slip_ratio - static_slip_ratio) * fade_value + static_slip_ratio;
			collision_point->wheel_data->raw_slip_ratio = (dynamic_raw_slip_ratio - static_raw_slip_ratio) * fade_value + static_raw_slip_ratio;
		}
		multiply_3d_matrix_vector(&collision_point->wheel_data->raw_applied_force, &collision_point->wheel_data->world_friction_attitude, &model_total_force);
		{
			float side;
			float max_lat_force;
			float applied_value;
			float min_long_force;
			float model_x;
			float tyre_long_force;
			VECTOR application_point;
			float max_long_force;
			float speed_factor;
			float rpm_ratio;
			float height;
			float model_z;
			float slow_applied_value;

			/* no more than what stops the movement within this step */
			rpm_ratio = (float)fabs(collision_point->wheel_data->rpm) * (1.0f / 300.0f);
			if (rpm_ratio < 0.0f)
				rpm_ratio_result = 0.0f;
			else
			{
				if (rpm_ratio > 1.0f)
					rpm_ratio_limited = 1.0f;
				else
					rpm_ratio_limited = rpm_ratio;
				rpm_ratio_result = rpm_ratio_limited;
			}
			fade_value = rpm_ratio_result;
			max_lat_force = (float)fabs(vector_xyz_dot_product_function(&collision_point->wheel_data->world_friction_attitude.xv, &body_velocity) * mass *
				one_over_rigid_body_delta_time);
			if (x_fmax < max_lat_force)
				x_fmax_result = x_fmax;
			else
				x_fmax_result = max_lat_force;
			x_fmax = x_fmax_result;
			max_long_force = (float)fabs((angular_velocity - forward_velocity) * mass * one_over_rigid_body_delta_time);
			if (z_fmax < max_long_force)
				long_force_result = z_fmax;
			else
				long_force_result = max_long_force;
			max_long_force = long_force_result;
			tyre_long_force = (float)fabs((angular_velocity - forward_velocity) * tyre_data->mass * one_over_rigid_body_delta_time);
			tyre_long_force *= fade_value * 2.0f + 1.0f;
			tyre_long_force *= tyre_data->radius;
			if (max_long_force < tyre_long_force)
				min_force_result = max_long_force;
			else
				min_force_result = tyre_long_force;
			min_long_force = min_force_result;
			model_x = CLAMP(model_total_force.x, -x_fmax, x_fmax);
			model_z = CLAMP(model_total_force.z, -max_long_force, max_long_force);
			VECTOR_SET(model_total_force, model_x, 0.0f, model_z, 0.0f);
			slow_applied_value = CLAMP(model_z, -min_long_force, min_long_force);
			applied_value = slow_applied_value + (model_total_force.z - slow_applied_value) * fade_value;
			collision_point->wheel_data->actual_applied_force.z = applied_value;
			multiply_3d_matrix_vector(&world_force, &collision_point->wheel_data->world_friction_attitude, &model_total_force);
			/* the faster the car, the further from the ground the force acts: it leans less */
			height = physics_friction_height * rb->centre_of_gravity.y;
			side = tyre_data->radius * 0.5f * (collision_point->position[0].x >= 0.0f ? 1.0f : -1.0f);
			speed_factor = (float)fabs(physics_data->speed) / physics_friction_height_speed;
			speed_factor = CLAMP(speed_factor, 0.0f, 1.0f);
			height *= speed_factor;
			VECTOR_SCALE_ADD(application_point, rb->attitude->yv, height, collision_point->world_position);
			side *= speed_factor;
			VECTOR_ADD_SCALED(application_point, rb->attitude->xv, -side);
			add_dynamic_force(&application_point, &world_force, -1.0f, collision_point->force_type, rb);
		}
	}
}
// FUNCTION: 0x500c00
void calculate_spring_forces(RIGID_BODY *rb, int initial_index, int source_index, int target_index, float delta_time)
{
	int loop;
	float one_over_delta_time = 1.0f / delta_time;
	DATABASE_SETUP *car_setup_data = car_states[rb->id].car_setup_data;

	for (loop = 0; loop < NUMBER_OF_WHEELS; loop++)
	{
		DATABASE_TYRE *tyre_data = car_states[rb->id].tyre_data[loop];
		float extension;
		int axel_index;
		VECTOR direction;
		int axel_type;

		axel_type = (loop >= 2) + 1;
		axel_index = axel_type;
		VECTOR_SUBTRACT(direction, rb->collision_points[loop].wheel_data->original_position, rb->collision_points[loop].position[source_index]);
		rb->collision_points[loop].wheel_data->delta_extension = rb->collision_points[loop].wheel_data->spring_extension[source_index];
		extension = direction.y - SETUP(car_setup_data->suspension_natural_length, axel_type);
		rb->collision_points[loop].wheel_data->spring_extension[source_index] = extension;
		rb->collision_points[loop].wheel_data->delta_extension -= rb->collision_points[loop].wheel_data->spring_extension[source_index];
		rb->collision_points[loop].wheel_data->spring_tension[source_index] = -(SETUP(car_setup_data->suspension_moe, axel_type) *
			rb->collision_points[loop].wheel_data->spring_extension[source_index]) * SETUP(car_setup_data->suspension_natural_length_reciprocal, axel_type);
		if (!rb->collision_points[loop].terrain_collision)
			rb->collision_points[loop].wheel_data->spring_tension[source_index] += rb->attitude->yv.y * (tyre_data->mass * physics_gravity);
		rb->collision_points[loop].wheel_data->spring_damping[source_index] = rb->collision_points[loop].wheel_data->delta_extension * one_over_delta_time *
			SETUP(car_setup_data->suspension_damping, axel_index);
	}
}

// FUNCTION: 0x500dd0
void calculate_centre_of_mass_and_inertia_tensor(RIGID_BODY *rb, PHYSICS_POINT_MASS *point_mass_list, ENTITY *car_en)
{
	float y_axis;
	VIEWPOINT attitude;
	float x_axis;
	int index;
	PHYSICS_POINT_MASS *point_mass;
	VIEWPOINT body_inertia_tensor;
	float z_axis;
	int loop;
	PHYSICS_DATA *physics_data;

	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		copy_matrix(&attitude, &rb->body_data->attitude[0]);
		copy_matrix(&body_inertia_tensor, &rb->body_data->body_inertia_tensor);
	}
	else
	{
		copy_matrix(&attitude, &rb->simple_body_data->attitude);
		copy_matrix(&body_inertia_tensor, &rb->simple_body_data->body_inertia_tensor);
	}
	index = rb->id;
	physics_data = PHYSICS_DATA_PTR(index);
	set_zero_matrix(&body_inertia_tensor);
	rb->mass = 0.0f;
	x_axis = 0.0f;
	y_axis = 0.0f;
	z_axis = 0.0f;
	for (point_mass = point_mass_list; point_mass; point_mass = point_mass->next)
	{
		float mass;
		VECTOR position;
		float x;
		float y;
		float z;

		VECTOR_MULTIPLY(position, point_mass->position, rb->body_data_scaling_vector);
		mass = point_mass->mass * rb->body_data_scaling_vector.w;
		if (physics_data->material_data)
			mass *= physics_data->material_data->mass_scaling_factor;
		if (point_mass->type == POINT_MASS_TYPE_FUEL)
		{
			DATABASE_SETUP *setup_data = physics_data->car_setup_data;

			mass = setup_data->mass.mass;
			position = *(VECTOR *)setup_data->mass.position;
		}
		if (physics_data->body_data)
			mass *= physics_data->body_data->mass_scaling_factor;
		x = position.x;
		y = position.y;
		z = position.z;
		body_inertia_tensor.xv.x += physics_inertia_tensor_multiplier * mass * (y * y + z * z);
		body_inertia_tensor.yv.y += physics_inertia_tensor_multiplier * mass * (x * x + z * z);
		body_inertia_tensor.zv.z += physics_inertia_tensor_multiplier * mass * (x * x + y * y);
		body_inertia_tensor.xv.y += x * y * (-physics_inertia_tensor_multiplier * mass);
		body_inertia_tensor.xv.z += x * z * (-physics_inertia_tensor_multiplier * mass);
		body_inertia_tensor.yv.x += x * y * (-physics_inertia_tensor_multiplier * mass);
		body_inertia_tensor.yv.z += y * z * (-physics_inertia_tensor_multiplier * mass);
		body_inertia_tensor.zv.x += x * z * (-physics_inertia_tensor_multiplier * mass);
		body_inertia_tensor.zv.y += y * z * (-physics_inertia_tensor_multiplier * mass);
		x_axis += mass * x;
		y_axis += mass * y;
		z_axis += mass * z;
		rb->mass += mass;
	}
	rb->inverse_mass = 1.0f / rb->mass;
	rb->centre_of_gravity.x = x_axis * rb->inverse_mass;
	rb->centre_of_gravity.y = y_axis * rb->inverse_mass;
	rb->centre_of_gravity.z = z_axis * rb->inverse_mass;
	rb->centre_of_gravity.w = 0.0f;
	multiply_3d_matrix_vector(&rb->world_centre_of_gravity, &attitude, &rb->centre_of_gravity);
	if (rb->type == RIGID_BODY_TYPE_CAR)
	{
		copy_matrix(&rb->body_data->body_inertia_tensor, &body_inertia_tensor);
		get_3d_inverse_matrix(&rb->body_data->inverse_body_inertia_tensor, &body_inertia_tensor);
		for (loop = 0; loop < NUMBER_OF_DEPTHS; loop++)
			calculate_inverse_world_inertia_tensor(rb, loop, 0, &rb->body_data->attitude[loop]);
	}
	else
	{
		copy_matrix(&rb->simple_body_data->body_inertia_tensor, &body_inertia_tensor);
		get_3d_inverse_matrix(&rb->simple_body_data->inverse_body_inertia_tensor, &body_inertia_tensor);
		calculate_inverse_world_inertia_tensor(rb, 0, 0, &attitude);
	}
	log_printf(LOG_FILENAME, "%s MASS: total %f, COG [%f, %f, %f]", rb->name, rb->mass, rb->centre_of_gravity.x, rb->centre_of_gravity.y,
		rb->centre_of_gravity.z);
}

// FUNCTION: 0x501140
float calculate_tyre_friction_max(RIGID_BODY *rb, COLLISION_POINT *collision_point, float mass)
{
	DATABASE_TYRE *tyre_data = car_states[rb->id].tyre_data[collision_point->id];
	float vertical_load;
	float overall_area_effect;
	float area;
	float friction_value;
	float max_area;
	float surface_friction;
	float friction_max;
	float max_width;
	float load_index;
	float area_factor;
	float *load_array;

	surface_friction = get_database_track_surface_info_data(collision_point->surface_type)->drag;
	max_area = 0.1f;
	friction_value = CLAMP(surface_friction, 0.0f, 1.0f);
	area = calculate_tyre_patch_grip(tyre_data, collision_point->wheel_data->world_camber_angle_cosine);
	max_width = 0.15f;
	area_factor = CLAMP(area / max_area, 0.0f, 1.0f);
	overall_area_effect = (1.0f - area_factor) * max_width + (1.0f - max_width);
	load_array = get_tyre_vertical_load(tyre_data);
	load_index = mass * 0.01f;
	vertical_load = get_interpolated_graph_value(load_array, load_index, NUMBER_OF_VERTICAL_LOADS);
	vertical_load *= 100.0f;
	friction_max = collision_point->wheel_data->magic_grip_number * collision_point->terrain_normal.y * (area * 5.4f + 0.8f);
	if (physics_friction_degrade_value > 0.0f)
	{
		float speed = (float)fabs(collision_point->wheel_data->rpm * (1.0f / 60.0f) * (tyre_data->radius * TWO_PI));

		speed *= 0.02f;
		friction_value -= speed * (physics_friction_degrade_value * friction_value);
	}
	friction_value *= overall_area_effect;
	collision_point->wheel_data->friction_value = friction_value;
	friction_max = friction_max * vertical_load * friction_value;
	friction_max *= track_wetness_scale;
	if (((CAR_ENTITY *)rb->en->data)->control_type == CONTROL_TYPE_AI)
		friction_max *= 1.25f;
	return friction_max;
}

/* The two tables of a tyre have a row for every slip angle, with the angle first, and a column for every 10 (or 5.26) percent of slip. */
// FUNCTION: 0x501330
float get_longitudinal_combined_value(float slip_ratio, float slip_angle, DATABASE_TYRE *tyre_data)
{
	float upper_combined_value;
	float ratio_gap;
	int slip_ratio_index;
	float angle_gap;
	float *values;
	float lower_combined_value;
	float *value_ptr1;
	int slip_angle_index;
	float *value_ptr2;

	slip_angle_index = 0;
	values = (float *)get_tyre_longitudinal_combined_values(tyre_data);
	slip_angle = (float)fabs(slip_angle) * (180.0f / PI);
	while (values[slip_angle_index * 11] < slip_angle)
		slip_angle_index++;
	slip_angle_index--;
	slip_angle_index = CLAMP(slip_angle_index, 0, NUMBER_OF_LONGITUDINAL_ROWS - 2);
	angle_gap = slip_angle - values[slip_angle_index * 11];
	angle_gap = angle_gap / (values[(slip_angle_index + 1) * 11] - values[slip_angle_index * 11]);
	slip_ratio *= 0.1f;
	slip_ratio_index = slip_ratio;
	slip_ratio_index = CLAMP(slip_ratio_index, 0, NUMBER_OF_LONGITUDINAL_COLUMNS - 3);
	ratio_gap = slip_ratio - slip_ratio_index;
	ratio_gap = CLAMP(ratio_gap, 0.0f, 1.0f);
	slip_ratio_index++;
	value_ptr1 = &values[slip_angle_index * 11 + slip_ratio_index];
	value_ptr2 = &values[(slip_angle_index + 1) * 11 + slip_ratio_index];
	lower_combined_value = value_ptr1[0] + (value_ptr2[0] - value_ptr1[0]) * angle_gap;
	upper_combined_value = value_ptr1[1] + (value_ptr2[1] - value_ptr1[1]) * angle_gap;
	lower_combined_value += (upper_combined_value - lower_combined_value) * ratio_gap;
	return lower_combined_value;
}

// FUNCTION: 0x5014c0
float get_lateral_combined_value(float slip_ratio, float slip_angle, DATABASE_TYRE *tyre_data)
{
	float upper_combined_value;
	float ratio_gap;
	int slip_ratio_index;
	float *values;
	float lower_combined_value;
	float angle_gap;
	float *value_ptr1;
	int slip_angle_index;
	float *value_ptr2;

	slip_angle_index = 0;
	values = (float *)get_tyre_lateral_combined_values(tyre_data);
	slip_angle = (float)fabs(slip_angle) * (180.0f / PI);
	while (values[slip_angle_index * 21] < slip_angle)
		slip_angle_index++;
	slip_angle_index--;
	slip_angle_index = CLAMP(slip_angle_index, 0, NUMBER_OF_LATERAL_ROWS - 2);
	angle_gap = slip_angle - values[slip_angle_index * 21];
	angle_gap = angle_gap / (values[(slip_angle_index + 1) * 21] - values[slip_angle_index * 21]);
	slip_ratio *= 0.19;
	slip_ratio_index = slip_ratio;
	slip_ratio_index = CLAMP(slip_ratio_index, 0, NUMBER_OF_LATERAL_COLUMNS - 3);
	ratio_gap = slip_ratio - slip_ratio_index;
	ratio_gap = CLAMP(ratio_gap, 0.0f, 1.0f);
	slip_ratio_index++;
	value_ptr1 = &values[slip_angle_index * 21 + slip_ratio_index];
	value_ptr2 = &values[(slip_angle_index + 1) * 21 + slip_ratio_index];
	lower_combined_value = value_ptr1[0] + (value_ptr2[0] - value_ptr1[0]) * angle_gap;
	upper_combined_value = value_ptr1[1] + (value_ptr2[1] - value_ptr1[1]) * angle_gap;
	lower_combined_value += (upper_combined_value - lower_combined_value) * ratio_gap;
	return lower_combined_value;
}

/* For bodies that aren't cars. */
// FUNCTION: 0x501650
float get_rigid_body_energy(RIGID_BODY *rb)
{
	float potential_energy;
	VECTOR energy_vector;
	float smallest_elevation;
	float rotational_energy;
	float kinetic_energy;
	float half_mass;
	float energy;
	int loop;

	multiply_3d_matrix_vector(&energy_vector, &rb->simple_body_data->inverse_body_inertia_tensor, &rb->simple_body_data->angular_velocity);
	rotational_energy = vector_xyz_magnitude(&energy_vector) * 0.5f;
	half_mass = rb->mass * 0.5f;
	energy = vector_xyz_magnitude(&rb->simple_body_data->velocity_cm);
	kinetic_energy = energy * half_mass;
	smallest_elevation = MAX_FLOAT;
	for (loop = 0; loop < rb->number_of_collision_points; loop++)
	{
		if (rb->collision_points[loop].do_terrain_check)
		{
			float elevation;
			VECTOR position;

			VECTOR_ADD(position, rb->collision_points[loop].world_position, rb->simple_body_data->position_cm);
			elevation = position.y;
			elevation -= rb->collision_points[loop].terrain_elevation_point.y;
			if (elevation < smallest_elevation)
				smallest_elevation = elevation;
		}
	}
	potential_energy = rb->mass * smallest_elevation * 9.81f;
	potential_energy = MAX(potential_energy, 0.0f);
	energy = rotational_energy + kinetic_energy + potential_energy;
	return energy;
}

/* The part of the track a body is in. */
// FUNCTION: 0x501790
int get_rigid_body_list_index(RIGID_BODY *rb)
{
	PHYSICS_DATA *physics_data = PHYSICS_DATA_PTR(rb->id);
	int index = (float)fabs(physics_data->interpolant) * NUMBER_OF_RIGID_BODY_LISTS;

	return CLAMP(index, 0, NUMBER_OF_RIGID_BODY_LISTS - 1);
}

/* Puts a body into the list of the part of the track it has moved to. */
// FUNCTION: 0x5017f0
void update_rigid_body_list_index(RIGID_BODY *rb, LINKED_LIST_ELEMENT *list_element)
{
	PHYSICS_DATA *physics_data = PHYSICS_DATA_PTR(rb->id);
	int index = get_rigid_body_list_index(rb);

	if (index != physics_data->rigid_body_list_index)
	{
		remove_linked_list_element_from_linked_list(list_element);
		insert_linked_list_element_into_linked_list(list_element, rigid_body_list[index], NULL);
		physics_data->rigid_body_list_index = index;
	}
}

// FUNCTION: 0x501850
void set_physics_system_state(PHYSICS_SYSTEM_STATE state)
{
	physics_system_state = state;
}

// FUNCTION: 0x501860
PHYSICS_SYSTEM_STATE get_physics_system_state(void)
{
	return physics_system_state;
}

// FUNCTION: 0x501870
void set_rigid_body_active(RIGID_BODY *rb, int flag)
{
	PHYSICS_DATA *physics_data = PHYSICS_DATA_PTR(rb->id);
	int index = physics_data->rigid_body_list_index;
	LINKED_LIST_ELEMENT *list_element;

	if (flag)
	{
		if (!rb->active_flag)
		{
			list_element = get_linked_list_element_from_data(inactive_rigid_body_list, rb);
			remove_linked_list_element_from_linked_list(list_element);
			insert_linked_list_element_into_linked_list(list_element, rigid_body_list[index], NULL);
		}
	}
	else
	{
		if (rb->active_flag)
		{
			list_element = get_linked_list_element_from_data(rigid_body_list[index], rb);
			remove_linked_list_element_from_linked_list(list_element);
			insert_linked_list_element_into_linked_list(list_element, inactive_rigid_body_list, NULL);
		}
	}
	rb->active_flag = flag;
}

// FUNCTION: 0x501920
void set_rigid_body_collision_flag(RIGID_BODY *rb, int flag)
{
	rb->collision_flag = flag;
}

// FUNCTION: 0x501930
void set_rigid_body_delta_time(float time)
{
	rigid_body_delta_time = time / rigid_body_slow_motion;
	if (rigid_body_delta_time != 0.0f)
		one_over_rigid_body_delta_time = 1.0f / rigid_body_delta_time;
	else
		one_over_rigid_body_delta_time = MAX_FLOAT;
}

// FUNCTION: 0x501970
void set_physics_gravity(float new_gravity)
{
	physics_gravity = new_gravity;
	one_over_physics_gravity = 1.0f / new_gravity;
}

// FUNCTION: 0x501990
void set_physics_input_data_flag(int physics_id, int flag)
{
	car_states[physics_id].valid_data_flag = flag;
}

// FUNCTION: 0x5019a0
int get_physics_input_data_flag(int physics_id)
{
	return car_states[physics_id].valid_data_flag;
}

// FUNCTION: 0x5019c0
LINKED_LIST *get_rigid_body_list(int index)
{
	return rigid_body_list[index];
}

// FUNCTION: 0x5019d0
void set_disable_all_physics_flag(int flag)
{
	disable_all_physics_flag = flag;
}

// FUNCTION: 0x5019e0
int get_disable_all_physics_flag(void)
{
	return disable_all_physics_flag;
}

// FUNCTION: 0x5019f0
int get_rigid_body_frame_count(void)
{
	return rigid_body_frame_count;
}

// FUNCTION: 0x501a00
void set_rigid_body_frame_count(int count)
{
	rigid_body_frame_count = count;
}

/* The value between two entries of a table. */
// FUNCTION: 0x501a10
float get_interpolated_graph_value(float *graph_array, float value, int number_of_indices)
{
	int index = value;
	float interpolant;
	float lower;

	index = CLAMP(index, 0, number_of_indices - 1);
	lower = index;
	interpolant = CLAMP(value - lower, 0.0f, 1.0f);
	return graph_array[index] + (graph_array[index + 1] - graph_array[index]) * interpolant;
}
