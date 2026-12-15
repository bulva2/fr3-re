/* The structs of the databases a car is made of (db_body.c, db_engin.c, db_gearb.c, db_setup.c, db_tyre.c) and their
   lookups. Header name ours. */
#ifndef CAR_PARTS_H
#define CAR_PARTS_H

#define NUMBER_OF_TORQUE_VALUES 18
#define NUMBER_OF_GEARS 10
#define NUMBER_OF_TYRE_SAMPLE_TYPES 15
#define NUMBER_OF_SOUND_CURVE_POINTS 10
#define NUMBER_OF_LATERAL_COLUMNS 21
#define NUMBER_OF_LONGITUDINAL_COLUMNS 11

typedef struct
{
	float x;
	float y;
	float z;
	float w;
} VECTOR;

/* FR3's object ids are packed bitfields (as in db_mat.c); field names ours */
typedef struct
{
	unsigned int database : 8;
	unsigned int type : 4;
	unsigned int scene : 4;
	unsigned int number : 16;
} OBJECT_3D_ID;

typedef struct PHYSICS_POINT_MASS_STRUCT
{
	int type;
	VECTOR position;
	float mass;
	struct PHYSICS_POINT_MASS_STRUCT *next;
} PHYSICS_POINT_MASS;

typedef struct PHYSICS_AEROFOIL_STRUCT
{
	int type;
	float area;
	VECTOR normal;
	VECTOR original_tl_position;
	VECTOR original_tr_position;
	VECTOR tl_position;
	VECTOR tr_position;
	VECTOR br_position;
	VECTOR bl_position;
	struct PHYSICS_AEROFOIL_STRUCT *next;
} PHYSICS_AEROFOIL;

typedef struct COLLISION_SPHERE_STRUCT
{
	VECTOR position;
	float radius;
	struct COLLISION_SPHERE_STRUCT *next;
} COLLISION_SPHERE;

typedef struct DATABASE_BODY_STRUCT
{
	char generic_body_flag;
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_BODY_STRUCT *inherit_data;
	char open_top;
	PHYSICS_POINT_MASS *point_mass_list;
	PHYSICS_AEROFOIL *aerofoil_list;
	COLLISION_SPHERE *collision_sphere_list;
	float bumper_height[3];
	float fuel_tank_capacity;
	float model_cd_factor;
	float model_downforce_factor;
	float overall_mass;
	float mass_scaling_factor;
	VECTOR dimensions;
	char object_3d_shape_name[DATABASE_NAME_LENGTH];
	OBJECT_3D_ID database_id;
	OBJECT_3D_ID sub_object_id;
} DATABASE_BODY_STRUCT;

typedef DATABASE_BODY_STRUCT DATABASE_BODY;

typedef struct DATABASE_ENGINE_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	char location_type;
	struct DATABASE_ENGINE_STRUCT *inherit_engine;
	float fuel_cutoff;
	float engine_braking;
	float torque_modifier;
	float roughness;
	float peak_power_rpm;
	float max_rpm;
	float capacity;
	float tickover_rpm;
	float torque_array[NUMBER_OF_TORQUE_VALUES];
	float max_turbo_pressure;
	float flywheel_mass;
	float flywheel_radius;
	float accelerator_speed;
	char number_of_turbos;
	char number_of_cylinders;
	int aspiration_type;
	float max_airflow;
	float turbo_mass;
	float one_over_turbo_mass;
	float max_fuelflow;
	float max_delta_fuelflow;
} DATABASE_ENGINE_STRUCT;

typedef DATABASE_ENGINE_STRUCT DATABASE_ENGINE;

typedef struct DATABASE_GEARBOX_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	float clutch_speed;
	float clutch_max_power;
	float torque_shift;
	float drive_split;
	int transmission_type;
	int diff_type;
	int drive_type;
	char anti_wheelspin;
	char anti_wheelskid;
} DATABASE_GEARBOX_STRUCT;

typedef DATABASE_GEARBOX_STRUCT DATABASE_GEARBOX;

typedef struct SETUP_PAIR_STRUCT
{
	float unknown;
	float front;
	float rear;
} SETUP_PAIR;

typedef struct SETUP_MASS_STRUCT
{
	int type;
	float position[4];
	float mass;
	float unknown;
} SETUP_MASS;

typedef struct DATABASE_SETUP_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	char number_of_gears;
	float relaxation_length;
	float gearing[NUMBER_OF_GEARS];
	SETUP_PAIR brake_pad_friction;
	float brake_distribution;
	SETUP_PAIR aerofoil_angles;
	SETUP_PAIR car_ground_clearance;
	SETUP_PAIR anti_rollbar_stiffness;
	SETUP_PAIR anti_dive_stiffness;
	SETUP_PAIR suspension_moe;
	SETUP_PAIR suspension_damping;
	SETUP_PAIR suspension_natural_length;
	SETUP_PAIR suspension_natural_length_reciprocal;
	SETUP_PAIR suspension_min_extension;
	SETUP_PAIR suspension_max_extension;
	SETUP_PAIR suspension_upper_tie_length;
	SETUP_PAIR suspension_lower_tie_length;
	SETUP_PAIR suspension_inner_tie_spacing;
	SETUP_PAIR suspension_outer_tie_spacing;
	SETUP_PAIR wheel_spacing;
	SETUP_PAIR wheel_toe_in;
	SETUP_MASS mass;
} DATABASE_SETUP_STRUCT;

typedef DATABASE_SETUP_STRUCT DATABASE_SETUP;

typedef float LONGITUDINAL_ROW[NUMBER_OF_LONGITUDINAL_COLUMNS];
typedef float LATERAL_ROW[NUMBER_OF_LATERAL_COLUMNS];

typedef struct TYRE_SOUND_INFO_STRUCT
{
	float unknown[NUMBER_OF_TYRE_SAMPLE_TYPES];
	float volume[NUMBER_OF_TYRE_SAMPLE_TYPES];
	float curve[NUMBER_OF_TYRE_SAMPLE_TYPES][NUMBER_OF_SOUND_CURVE_POINTS];
} TYRE_SOUND_INFO;

typedef struct DATABASE_TYRE_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_TYRE_STRUCT *parent;
	float road_magic_grip_number;
	float offroad_magic_grip_number;
	float wet_magic_grip_percentage;
	float tyre_grip_depth;
	float radius;
	float tyre_patch_length;
	float width;
	float mass;
	float one_over_mass;
	float one_over_radius;
	float rolling_resistance;
	LONGITUDINAL_ROW *longitudinal_combined_values;
	LATERAL_ROW *lateral_combined_values;
	float *vertical_load;
	float *camber_thrust;
	TYRE_SOUND_INFO *sound_info;
} DATABASE_TYRE_STRUCT;

typedef DATABASE_TYRE_STRUCT DATABASE_TYRE;

extern DATABASE_BODY *get_database_body_data(char *name);
extern DATABASE_ENGINE *get_database_engine_data(char *name);
extern DATABASE_GEARBOX *get_database_gearbox_data(char *name);
extern DATABASE_SETUP *get_database_setup_data(char *name);
extern DATABASE_TYRE *get_database_tyre_data(char *name);
extern float *get_tyre_vertical_load(DATABASE_TYRE *tyre);
extern LONGITUDINAL_ROW *get_tyre_longitudinal_combined_values(DATABASE_TYRE *tyre);
extern float calculate_tyre_patch_grip(DATABASE_TYRE *tyre, float x);

#endif
