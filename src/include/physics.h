/* The rigid body system (\fr3\source\physics\physics.c) and its types. Header name is ours. The members of a body, its data, its collision points
   and its wheels have their original names, from the dump phy_dbg.c prints; function and enum names are FR2's where FR2 has them. */
#ifndef PHYSICS_H
#define PHYSICS_H

#include <vector.h>
#include <linklist.h>
#include <entity.h>
#include <obj3d.h>

#define NUMBER_OF_DEPTHS 5					/* the start of a step and the four slopes of the Runge-Kutta integration */
#define NUMBER_OF_WHEELS 4
#define NUMBER_OF_BOX_POINTS 8
#define NUMBER_OF_CAR_POINTS 14				/* the four wheels, then the body's corners */
#define NUMBER_OF_RIGID_BODY_LISTS 10		/* the track is cut into as many parts, each with a list of the bodies in it */
#define NUMBER_OF_CAR_BODIES 6
#define MAX_RIGID_BODIES 26					/* the cars and the 20 cubes of physcube.c */

typedef enum
{
	RIGID_BODY_TYPE_INVALID,
	RIGID_BODY_TYPE_CONE,
	RIGID_BODY_TYPE_CUBE,
	RIGID_BODY_TYPE_CYLINDER,
	RIGID_BODY_TYPE_SPHERE,
	RIGID_BODY_TYPE_CAR
} RIGID_BODY_TYPE;

typedef enum
{
	PHYSICS_SYSTEM_STATE_INVALID,
	PHYSICS_SYSTEM_STATE_DEINITIALISED,
	PHYSICS_SYSTEM_STATE_DEINITIALISING,
	PHYSICS_SYSTEM_STATE_INITIALISED,
	PHYSICS_SYSTEM_STATE_INITIALISING,
	PHYSICS_SYSTEM_STATE_PRE_ITERATING,
	PHYSICS_SYSTEM_STATE_RUNNING,
	PHYSICS_SYSTEM_STATE_UNINITIALISED,
	NUM_PHYSICS_SYSTEM_STATES
} PHYSICS_SYSTEM_STATE;

typedef enum
{
	PHYSICS_FORCE_INVALID,
	PHYSICS_FORCE_GRAVITY,
	PHYSICS_FORCE_FRICTION_GENERAL,
	PHYSICS_FORCE_FRICTION_FRONT_LEFT,
	PHYSICS_FORCE_FRICTION_FRONT_RIGHT,
	PHYSICS_FORCE_FRICTION_BACK_LEFT,
	PHYSICS_FORCE_FRICTION_BACK_RIGHT,
	PHYSICS_FORCE_GAMEPLAY,
	PHYSICS_FORCE_SPRING_TENSION,
	PHYSICS_FORCE_SPRING_DAMPING,
	PHYSICS_FORCE_SPRING_STOP,
	PHYSICS_FORCE_SURFACE_DRAG_ON_BODY,
	PHYSICS_FORCE_COLLISION,
	PHYSICS_FORCE_CAMBER_THRUST,
	PHYSICS_FORCE_AERODYNAMIC,
	PHYSICS_FORCE_ANTI_DIVE,
	PHYSICS_FORCE_ANTI_ROLL,
	PHYSICS_FORCE_TEST,
	NUM_PHYSICS_FORCES
} PHYSICS_FORCE_TYPE;

typedef enum
{
	GAMEPLAY_MODIFICATION_INVALID,
	GAMEPLAY_MODIFICATION_ANTI_LOCK_BRAKES,
	GAMEPLAY_MODIFICATION_INCREASE_DAMPING,
	GAMEPLAY_MODIFICATION_INCREASE_LOW_SPEED_GRIP,
	GAMEPLAY_MODIFICATION_RETURN_TO_CENTRE_LINE,
	GAMEPLAY_MODIFICATION_SLIDE_CORRECTION,
	GAMEPLAY_MODIFICATION_TRACTION_CONTROL,
	NUM_GAMEPLAY_MODIFICATION_TYPES
} GAMEPLAY_MODIFICATION_TYPE;

/* What a collision point belongs to (names ours). */
typedef enum
{
	COLLISION_POINT_TYPE_INVALID,
	COLLISION_POINT_TYPE_BODY,
	COLLISION_POINT_TYPE_WHEEL,
	COLLISION_POINT_TYPE_SPHERE
} COLLISION_POINT_TYPE;

typedef struct
{
	VIEWPOINT world_friction_attitude;			/* 0x00 */
	VECTOR original_position;					/* 0x40 */
	VECTOR world_original_position;				/* 0x50 */
	VECTOR friction_vector;						/* 0x60 */
	VECTOR raw_applied_force;					/* 0x70 */
	VECTOR dynamic_actual_applied_force;		/* 0x80 */
	VECTOR actual_applied_force;				/* 0x90 */
	float x_fmax;								/* 0xa0 */
	float z_fmax;								/* 0xa4 */
	float friction_max;							/* 0xa8 */
	float friction_value;						/* 0xac */
	float magic_grip_number;					/* 0xb0 */
	float gameplay_friction_value_addition;		/* 0xb4 */
	float model_camber_angle;					/* 0xb8 */
	float world_camber_angle;					/* 0xbc */
	float world_camber_angle_cosine;			/* 0xc0 */
	float rpm;									/* 0xc4 */
	float delta_wheel_angle;					/* 0xc8 */
	float wheel_angle;							/* 0xcc */
	float wheel_heading;						/* 0xd0 */
	float slip_angle;							/* 0xd4 */
	float slip_ratio;							/* 0xd8 */
	float raw_slip_angle;						/* 0xdc */
	float raw_slip_ratio;						/* 0xe0 */
	float lateral_wheel_slip_angle;				/* 0xe4 */
	float longitudinal_wheel_slip_ratio;		/* 0xe8 */
	float delta_extension;						/* 0xec */
	float spring_tension[NUMBER_OF_DEPTHS];		/* 0xf0 */
	float spring_acceleration[NUMBER_OF_DEPTHS];	/* 0x104 */
	float spring_damping[NUMBER_OF_DEPTHS];		/* 0x118 */
	float spring_velocity[NUMBER_OF_DEPTHS];	/* 0x12c */
	float spring_extension[NUMBER_OF_DEPTHS];	/* 0x140 */
	unsigned char powered;						/* 0x154 */
} WHEEL_DATA;									/* 0x158 */

typedef struct
{
	VECTOR position[NUMBER_OF_DEPTHS];			/* 0x00, in the body's own coordinates */
	VECTOR world_position;						/* 0x50, turned with the body, relative to its centre */
	int collision_type;							/* 0x60 */
	int texture_index;							/* 0x64 */
	object_3d_id_number texture_id;				/* 0x68 */
	float friction_coe;							/* 0x6c */
	float coefficient_of_restitution;			/* 0x70 */
	VECTOR terrain_normal;						/* 0x74 */
	VECTOR terrain_direction;					/* 0x84 */
	VECTOR terrain_elevation_point;				/* 0x94 */
	VECTOR terrain_look_behind_point;			/* 0xa4 */
	VECTOR terrain_look_behind_normal;			/* 0xb4 */
	VECTOR terrain_look_ahead_point;			/* 0xc4 */
	VECTOR terrain_look_ahead_normal;			/* 0xd4 */
	float terrain_gap;							/* 0xe4 */
	float terrain_t_value;						/* 0xe8 */
	float on_surface_timer;						/* 0xec */
	float terrain_amplitude;					/* 0xf0 */
	float one_over_terrain_gap;					/* 0xf4 */
	void *terrain_cache;						/* 0xf8 */
	unsigned char terrain_collision;			/* 0xfc */
	WHEEL_DATA *wheel_data;						/* 0x100 */
	unsigned char id;							/* 0x104 */
	unsigned char do_terrain_check;				/* 0x105 */
	unsigned char surface_type;					/* 0x106 */
	unsigned char force_type;					/* 0x107 */
	unsigned char sliding;						/* 0x108 */
} COLLISION_POINT;								/* 0x10c */

/* What changes while the physics steps run. A car has every value for each depth of the integration ... */
typedef struct
{
	VIEWPOINT attitude[NUMBER_OF_DEPTHS];		/* 0x000 */
	VIEWPOINT delta_attitude[NUMBER_OF_DEPTHS];	/* 0x140 */
	VIEWPOINT body_inertia_tensor;				/* 0x280 */
	VIEWPOINT inverse_body_inertia_tensor;		/* 0x2c0 */
	VIEWPOINT inverse_world_inertia_tensor[NUMBER_OF_DEPTHS];	/* 0x300 */
	VECTOR torque[NUMBER_OF_DEPTHS];			/* 0x440 */
	VECTOR linear_force[NUMBER_OF_DEPTHS];		/* 0x490 */
	VECTOR angular_momentum[NUMBER_OF_DEPTHS];	/* 0x4e0 */
	VECTOR angular_velocity[NUMBER_OF_DEPTHS];	/* 0x530 */
	VECTOR position_cm[NUMBER_OF_DEPTHS];		/* 0x580 */
	VECTOR velocity_cm[NUMBER_OF_DEPTHS];		/* 0x5d0 */
	VECTOR acceleration_cm[NUMBER_OF_DEPTHS];	/* 0x620 */
} BODY_DATA;									/* 0x670 */

/* ... all others are moved in a single step and have one of each. */
typedef struct
{
	VIEWPOINT attitude;							/* 0x000 */
	VIEWPOINT delta_attitude;					/* 0x040 */
	VIEWPOINT body_inertia_tensor;				/* 0x080 */
	VIEWPOINT inverse_body_inertia_tensor;		/* 0x0c0 */
	VIEWPOINT inverse_world_inertia_tensor;		/* 0x100 */
	VECTOR torque;								/* 0x140 */
	VECTOR linear_force;						/* 0x150 */
	VECTOR angular_momentum;					/* 0x160 */
	VECTOR angular_velocity;					/* 0x170 */
	VECTOR position_cm;							/* 0x180 */
	VECTOR velocity_cm;							/* 0x190 */
	VECTOR acceleration_cm;						/* 0x1a0 */
} SIMPLE_BODY_DATA;								/* 0x1b0 */

typedef struct
{
	signed char id;								/* 0x00, index into car_states */
	unsigned char type;							/* 0x01, RIGID_BODY_TYPE */
	unsigned char active_flag;					/* 0x02 */
	unsigned char data_3;						/* 0x03, 1 from the start; func_501920 sets it */
	unsigned char inertial_mass_type;			/* 0x04 */
	unsigned char number_of_collision_points;	/* 0x05 */
	unsigned char collided_count;				/* 0x06 */
	unsigned char next_free_force;				/* 0x07 */
	char *name;									/* 0x08 */
	ENTITY *en;									/* 0x0c */
	float mass;									/* 0x10 */
	float inverse_mass;							/* 0x14 */
	float energy;								/* 0x18 */
	float heading;								/* 0x1c */
	int collision_type;							/* 0x20 */
	float collision_dot_product;				/* 0x24 */
	float collision_type_range;					/* 0x28 */
	union										/* 0x2c */
	{
		BODY_DATA *body_data;					/* of a car */
		SIMPLE_BODY_DATA *simple_body_data;		/* of any other body */
	};
	VECTOR *velocity;							/* 0x30, these three point into body_data */
	VECTOR *position;							/* 0x34 */
	VIEWPOINT *attitude;						/* 0x38 */
	VECTOR centre_of_gravity;					/* 0x3c */
	VECTOR delta_velocity_cm;					/* 0x4c */
	VECTOR physics_angular_damping;				/* 0x5c */
	VECTOR world_centre_of_gravity;				/* 0x6c */
	VECTOR body_data_scaling_vector;			/* 0x7c */
	VECTOR world_angular_velocity_zero_depth;	/* 0x8c */
	COLLISION_POINT *collision_points;			/* 0x9c */
	float x_min;								/* 0xa0 */
	float y_min;								/* 0xa4 */
	float z_min;								/* 0xa8 */
	float x_max;								/* 0xac */
	float y_max;								/* 0xb0 */
	float z_max;								/* 0xb4 */
	float physics_linear_damping;				/* 0xb8 */
} RIGID_BODY;									/* 0xbc */

struct DATABASE_BODY_STRUCT;
struct DATABASE_BRAKE_STRUCT;
struct DATABASE_CAR_STRUCT;
struct DATABASE_CONTROL_STRUCT;
struct DATABASE_ENGINE_STRUCT;
struct DATABASE_GEARBOX_STRUCT;
struct DATABASE_MATERIAL_STRUCT;
struct DATABASE_SETUP_STRUCT;
struct DATABASE_TYRE_STRUCT;
struct PHYSICS_POINT_MASS_STRUCT;
struct COLLISION_SPHERE_STRUCT;

/* how much a car's rotation is damped, at rest and at physics_max_damping_speed; declared up here for the order of physics.c's globals */
extern VECTOR physics_vehicle_max_damping;
extern VECTOR physics_vehicle_min_damping;

/* What the physics needs to know about a body and the game reads back, one for every id (FR2's physics_input_data). */
typedef struct
{
	VECTOR slip_stream_wind;					/* 0x000 */
	char data_10[0x1e0];
	RIGID_BODY *rb;								/* 0x1f0 */
	int rigid_body_list_index;					/* 0x1f4 */
	int data_1f8;								/* 0x1f8 */
	int control_type;							/* 0x1fc */
	int controller;								/* 0x200 */
	int data_204;								/* 0x204 */
	int current_vertex;							/* 0x208 */
	int gear;									/* 0x20c */
	int skid_status[NUMBER_OF_WHEELS];			/* 0x210 */
	object_3d_id_number object_id;				/* 0x220 */
	float total_interpolant;					/* 0x224 */
	float interpolant;							/* 0x228 */
	float flywheel_rpm;							/* 0x22c */
	float data_230;								/* 0x230 */
	float speed;								/* 0x234 */
	float data_238;								/* 0x238 */
	float average_speed;						/* 0x23c */
	float wheel_height[NUMBER_OF_WHEELS];		/* 0x240 */
	float wheel_heading[NUMBER_OF_WHEELS];		/* 0x250 */
	float wheel_camber[NUMBER_OF_WHEELS];		/* 0x260 */
	float wheel_rpm[NUMBER_OF_WHEELS];			/* 0x270 */
	float brake_temperature[NUMBER_OF_WHEELS];	/* 0x280 */
	struct DATABASE_CAR_STRUCT *car_data;		/* 0x290 */
	struct DATABASE_SETUP_STRUCT *car_setup_data;	/* 0x294 */
	struct DATABASE_CONTROL_STRUCT *control_data;	/* 0x298 */
	struct DATABASE_BRAKE_STRUCT *brake_data;	/* 0x29c */
	struct DATABASE_BODY_STRUCT *body_data;		/* 0x2a0 */
	struct DATABASE_ENGINE_STRUCT *engine_data;	/* 0x2a4 */
	struct DATABASE_GEARBOX_STRUCT *gearbox_data;	/* 0x2a8 */
	struct DATABASE_MATERIAL_STRUCT *material_data;	/* 0x2ac */
	struct DATABASE_TYRE_STRUCT *tyre_data[NUMBER_OF_WHEELS];	/* 0x2b0 */
	struct PHYSICS_POINT_MASS_STRUCT *point_mass_list;	/* 0x2c0 */
	struct COLLISION_SPHERE_STRUCT *collision_sphere_list;	/* 0x2c4 */
	int data_2c8;								/* 0x2c8, cleared every step */
	int events[9];								/* 0x2cc, cleared before the first step of a frame; [5] backfire, [6] gear change */
	char data_2f0[0x14];
	float gameplay_low_speed_grip_max_speed;	/* 0x304 */
	float gameplay_low_speed_grip_multiplier;	/* 0x308 */
	unsigned char use_gameplay_modification[NUM_GAMEPLAY_MODIFICATION_TYPES];	/* 0x30c */
	unsigned char use_gameplay_modification_override[NUM_GAMEPLAY_MODIFICATION_TYPES];	/* 0x313 */
	unsigned char flag;							/* 0x31a */
} PHYSICS_DATA;									/* 0x31c */

#define PHYSICS_DATA_PTR(id) ((id) > -1 ? &car_states[id] : NULL)

extern char *gameplay_modification_type_names[];
extern char *physics_system_state_names[];
extern int data_594888;							/* steps a second */
extern float data_5948a4;						/* the length of a step */
extern float data_5948ac;						/* and its reciprocal */
extern float data_5948c0;						/* air density */
extern PHYSICS_DATA car_states[MAX_RIGID_BODIES];

/* The func_ names are the ones other files call these by; FR2's names stand behind them. */
extern void func_4f9f00(void);					/* initialise_rigid_body_system */
extern void func_4fa070(void);					/* deinitialise_rigid_body_system */
extern void func_4fa0c0(void);
extern void destroy_all_rigid_bodies(void);
extern void func_4fa120(void);					/* pre_iterate_physics */
extern RIGID_BODY *func_4fa250(char *name, ENTITY *en, int type, int index, object_3d_id_number object_id, int inertial_mass_type,
	object_3d_id_number new_object_3d_id);		/* create_rigid_body */
extern void initialise_rigid_body(RIGID_BODY *rb, ENTITY *en, object_3d_id_number object_id, int inertial_mass_type,
	struct DATABASE_MATERIAL_STRUCT *material_data);
extern void destroy_rigid_body(void *rb_data);
extern void func_4fd2e0(int iteration);			/* update_physics_pre_stage */
extern void func_4fd850(int iteration, int number_of_iterations);	/* update_rigid_bodies */
extern void func_4fdad0(ENTITY *car_en, int physics_id);	/* set_physics_input_data */
extern void func_4fe5c0(VECTOR *position, VECTOR *direction, float force, int type, RIGID_BODY *rb);	/* add_dynamic_force */
extern void calculate_friction(RIGID_BODY *rb, COLLISION_POINT *collision_point);
extern void func_500dd0(RIGID_BODY *rb, struct PHYSICS_POINT_MASS_STRUCT *point_mass_list, ENTITY *car_en);	/* calculate_centre_of_mass_and_inertia_tensor */
extern float get_rigid_body_energy(RIGID_BODY *rb);
extern int get_rigid_body_list_index(RIGID_BODY *rb);
extern void set_physics_system_state(PHYSICS_SYSTEM_STATE state);
extern PHYSICS_SYSTEM_STATE func_501860(void);	/* get_physics_system_state */
extern void func_501870(RIGID_BODY *rb, int flag);	/* set_rigid_body_active */
extern void func_501920(RIGID_BODY *rb, int flag);
extern void func_501930(float time);			/* set_rigid_body_delta_time */
extern void set_physics_gravity(float new_gravity);
extern void set_physics_input_data_flag(int physics_id, int flag);
extern int get_physics_input_data_flag(int physics_id);
extern LINKED_LIST *func_5019c0(int index);		/* get_rigid_body_list */
extern void func_5019d0(int flag);				/* set_disable_all_physics_flag */
extern int func_5019e0(void);					/* get_disable_all_physics_flag */
extern int func_5019f0(void);					/* get_rigid_body_frame_count */
extern void func_501a00(int count);				/* set_rigid_body_frame_count */
extern float func_501a10(float *graph_array, float value, int number_of_indices);	/* get_interpolated_graph_value */

#endif
