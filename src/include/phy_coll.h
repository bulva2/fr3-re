/* \fr3\source\physics\phy_coll.c: collisions between rigid bodies, the ground, the track's walls and the obstacles. The function
   names are FR2's where it has them (header name too), the member names of the bodies are from phy_dbg.c's printed text. */
#ifndef PHY_COLL_H
#define PHY_COLL_H

#include <vector.h>
#include <entity.h>
#include <linklist.h>

#define NUMBER_OF_DEPTHS 5
#define NUMBER_OF_COLLISION_POINTS 14
#define NUMBER_OF_WHEELS 4
#define MAX_NUMBER_OF_COLLISION_SPHERES 30
#define NUMBER_OF_RIGID_BODY_LISTS 10

/* what a rigid body is; the first three are boxes with a collision point at each corner */
typedef enum
{
	RIGID_BODY_TYPE_INVALID,
	RIGID_BODY_TYPE_1,
	RIGID_BODY_TYPE_CUBE,
	RIGID_BODY_TYPE_3,
	RIGID_BODY_TYPE_SPHERE,
	RIGID_BODY_TYPE_VEHICLE
} RIGID_BODY_TYPES;

/* where a force acts, for apply_force() (0x4fe5c0) */
#define FORCE_TYPE_COLLISION 2
#define FORCE_TYPE_VEHICLE_COLLISION 12

/* how a body touches something: set by physics_set_collision_type(), which shifts it left by one bit for the back, two for
   the left and three for the right */
#define COLLISION_TYPE_WALL 0x2
#define COLLISION_TYPE_NEAR_WALL 0x20
#define COLLISION_TYPE_BODY 0x200
#define COLLISION_TYPE_NEAR_BODY 0x2000

typedef struct
{
	VIEWPOINT world_friction_attitude;
	VECTOR original_position;
	VECTOR world_original_position;
	VECTOR friction_vector;
	VECTOR raw_applied_force;
	VECTOR dynamic_actual_applied_force;
	VECTOR actual_applied_force;
	float x_fmax;
	float z_fmax;
	float friction_max;
	float friction_value;
	float magic_grip_number;
	float gameplay_friction_value_addition;
	float model_camber_angle;
	float world_camber_angle;
	float world_camber_angle_cosine;
	float rpm;
	float delta_wheel_angle;
	float wheel_angle;
	float wheel_heading;
	float slip_angle;
	float slip_ratio;
	float raw_slip_angle;
	float raw_slip_ratio;
	float lateral_wheel_slip_angle;
	float longitudinal_wheel_slip_ratio;
	float delta_extension;
	float spring_tension[NUMBER_OF_DEPTHS];
	float spring_acceleration[NUMBER_OF_DEPTHS];
	float spring_damping[NUMBER_OF_DEPTHS];
	float spring_velocity[NUMBER_OF_DEPTHS];
	float spring_extension[NUMBER_OF_DEPTHS];
	unsigned char powered;
} WHEEL_DATA;

typedef struct
{
	VECTOR position[NUMBER_OF_DEPTHS];
	VECTOR world_position;						/* relative to the body's position, but turned with it */
	int collision_type;
	int texture_index;
	int texture_id;
	float friction_coe;
	float coefficient_of_restitution;
	VECTOR terrain_normal;
	VECTOR terrain_direction;
	VECTOR terrain_elevation_point;
	VECTOR terrain_look_behind_point;
	VECTOR terrain_look_behind_normal;
	VECTOR terrain_look_ahead_point;
	VECTOR terrain_look_ahead_normal;
	float terrain_gap;
	float terrain_t_value;
	float on_surface_timer;
	float terrain_amplitude;
	float one_over_terrain_gap;
	void *terrain_cache;
	unsigned char terrain_collision;
	WHEEL_DATA *wheel_data;
	unsigned char id;
	unsigned char do_terrain_check;
	unsigned char surface_type;
	unsigned char force_type;
	unsigned char sliding;
} COLLISION_POINT;

/* What changes while the physics steps run, for every depth of the integration. */
typedef struct
{
	VIEWPOINT attitude[NUMBER_OF_DEPTHS];
	VIEWPOINT delta_attitude[NUMBER_OF_DEPTHS];
	VIEWPOINT body_inertia_tensor;
	VIEWPOINT inverse_body_inertia_tensor;
	VIEWPOINT inverse_world_inertia_tensor[NUMBER_OF_DEPTHS];
	VECTOR torque[NUMBER_OF_DEPTHS];
	VECTOR linear_force[NUMBER_OF_DEPTHS];
	VECTOR angular_momentum[NUMBER_OF_DEPTHS];
	VECTOR angular_velocity[NUMBER_OF_DEPTHS];
	VECTOR position_cm[NUMBER_OF_DEPTHS];
	VECTOR velocity_cm[NUMBER_OF_DEPTHS];
	VECTOR acceleration_cm[NUMBER_OF_DEPTHS];
} VEHICLE_BODY_DATA;

/* The same for every other type, which has a single depth. */
typedef struct
{
	VIEWPOINT attitude;
	VIEWPOINT delta_attitude;
	VIEWPOINT body_inertia_tensor;
	VIEWPOINT inverse_body_inertia_tensor;
	VIEWPOINT inverse_world_inertia_tensor;
	VECTOR torque;
	VECTOR linear_force;
	VECTOR angular_momentum;
	VECTOR angular_velocity;
	VECTOR position_cm;
	VECTOR velocity_cm;
	VECTOR acceleration_cm;
} BODY_DATA;

typedef struct
{
	signed char id;
	unsigned char type;
	unsigned char active_flag;
	unsigned char collision_flag;
	unsigned char inertial_mass_type;
	unsigned char number_of_collision_points;
	unsigned char collided_count;
	unsigned char next_free_force;
	char *name;
	ENTITY *en;
	float mass;
	float inverse_mass;
	float energy;
	float heading;
	int collision_type;
	float collision_dot_product;
	float collision_type_range;
	void *body_data;							/* VEHICLE_BODY_DATA or BODY_DATA */
	VECTOR *velocity;							/* these three point into body_data */
	VECTOR *position;
	VIEWPOINT *attitude;
	VECTOR centre_of_gravity;
	VECTOR delta_velocity_cm;
	VECTOR physics_angular_damping;
	VECTOR world_centre_of_gravity;
	VECTOR body_data_scaling_vector;
	VECTOR world_angular_velocity_zero_depth;
	COLLISION_POINT *collision_points;
	float x_min;
	float y_min;
	float z_min;
	float x_max;
	float y_max;
	float z_max;
	float physics_linear_damping;
} RIGID_BODY;

struct COLLISION_SPHERE_STRUCT;

/* phy_coll.c for the other files. FR2's names: func_505c70 is collision_check_rigid_body_and_obstacle_entities, func_507de0
   collision_check_sphere_with_rigid_body. */
void initialise_physics_collision_system(void);
void deinitialise_physics_collision_system(void);
void func_501ae0(void);
void collision_check_with_ground(RIGID_BODY *rb, float delta_time);
void pre_check_cube_with_ground(RIGID_BODY *rb, float delta_time);
void pre_check_vehicle_with_ground(RIGID_BODY *rb, float delta_time);
void collision_check_rigid_body_rigid_body(RIGID_BODY *current_rb, LINKED_LIST_ELEMENT *current_element, LINKED_LIST *test_list,
	float delta_time);
void collision_check_rigid_body_wall(RIGID_BODY *rb, float delta_time);
void func_505c70(void);
void func_506790(void);
int func_507de0(struct COLLISION_SPHERE_STRUCT *sphere, RIGID_BODY *rb, VECTOR *new_position);
void start_car_vibration(RIGID_BODY *rb);

#endif
