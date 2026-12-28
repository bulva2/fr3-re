/* \fr3\source\model\model.c: the car model, which simulates engine, clutch, gearbox, suspension, tyres and steering of every car.
   Original range 0x50b3f0-0x51378d. Function names from FR2 where it has them, member names from the debug dump's messages (modeldbg.c). */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <entity.h>
#include <obj3d.h>
#include <ent_data.h>
#include <linklist.h>
#include <hud.h>
#include <vector.h>
#include <matrix.h>
#include <gd_funcs.h>
#include <gp_misc.h>
#include "../database/database.h"
#include "../database/car_parts.h"
#include "../database/db_car.h"
#include "../database/surface.h"

#define PI 3.14159265359f
#define PI_DOUBLE 3.14159265358979
#define CAMERA_FOV(en) (*(float *)((char *)(en)->data + 0x10c))
#define VECTOR_COPY(a, b) (a).x = (b).x, (a).y = (b).y, (a).z = (b).z, (a).w = (b).w
#define VECTOR_SET(v, value) (v).x = (value), (v).y = (value), (v).z = (value), (v).w = (value)
#define VECTOR_ADD(r, a, b) (r).x = (a).x + (b).x, (r).y = (a).y + (b).y, (r).z = (a).z + (b).z, (r).w = (a).w + (b).w
#define VECTOR_SUBTRACT(r, a, b) (r).x = (a).x - (b).x, (r).y = (a).y - (b).y, (r).z = (a).z - (b).z, (r).w = (a).w - (b).w
#define VECTOR_SCALE(v, s) (v).x *= (s), (v).y *= (s), (v).z *= (s), (v).w *= (s)
#define VECTOR_ADD_SCALED(v, a, s) (v).x += (a).x * (s), (v).y += (a).y * (s), (v).z += (a).z * (s), (v).w += (a).w * (s)
#define VECTOR_SCALE_ADD(r, a, s, b) (r).x = (a).x * (s) + (b).x, (r).y = (a).y * (s) + (b).y, (r).z = (a).z * (s) + (b).z, (r).w = (a).w * (s) + (b).w
#define TWO_PI 6.2831853f
#define RAD(x) ((x) * (PI / 180.0f))
#define DEG(x) ((x) * (180.0f / PI))
#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : (x) > (hi) ? (hi) : (x))
#define SIGN(x) ((x) >= 0 ? 1.0f : -1.0f)
#define AXLE(loop) ((loop) < 2 ? 1 : 2)			/* index into the setup's and the tyre pairs: 1 front, 2 rear */
#define SETUP(pair, axle) (((float *)&(pair))[axle])
#define DATABASE_TYRES(car) ((DATABASE_TYRE **)&(car)->unknown)
#define CAR_TYPE_AI 3
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CAR_DATA(m) ((CAR_ENTITY *)(m)->physics->en->data)
#define CAR_DATABASE(m) ((DATABASE_CAR *)CAR_DATA(m)->car_data)
#define NUM_WHEELS 4
#define NUM_DEPTHS 5
#define LOG_FILE "logfile\\model.log"
#define CONTROL_TYPE_PLAYER 5
#define REPLAY_MODE_PLAYING 3
#define CAR_STATE_PTR(id) ((id) > -1 ? &car_states[id] : NULL)

typedef struct
{
	VECTOR axle;
	VECTOR unknown_10;
	VECTOR forward;
	VECTOR unknown_30;
	VECTOR position;							/* of the wheel's centre */
	VECTOR contact_position;
	VECTOR rolling_direction;
	char unknown_70[0x28];
	float ground_force;
	char unknown_9c[0xc];
	float load;
	char unknown_ac[0x4];
	float grip;
	float nitro_grip;
	float camber;
	float world_camber;
	float world_camber_sign;
	float rpm;
	float delta_angle;
	float angle;
	float heading;
	float lateral_slip;
	float longitudinal_slip;
	float lateral_velocity;
	float unknown_e0;
	float lateral_force;
	float unknown_e8;
	float extension;
	float compression[NUM_DEPTHS];
	char unknown_104[0x3c];
	float compression_length[NUM_DEPTHS];
	unsigned char powered;
} CAR_WHEEL;

typedef struct
{
	VECTOR position[NUM_DEPTHS];
	VECTOR offset;
	int unknown_60;
	int texture_index;
	unsigned int texture_id;
	char unknown_6c[0x8];
	VECTOR previous_normal;
	VECTOR previous_up;
	VECTOR previous_world_position;
	VECTOR world_position;
	VECTOR normal;
	VECTOR up_position;
	VECTOR last_normal;
	float height;
	float previous_height;
	float penetration;
	float unknown_f0;
	float unknown_f4;
	void *terrain_cache;
	unsigned char contact;
	CAR_WHEEL *wheel;
	char unknown_104;
	unsigned char active;
	unsigned char surface_type;
	char unknown_107;
	unsigned char traction_type;
	char unknown_109[0x3];
} CAR_WHEEL_POINT;

typedef struct
{
	VIEWPOINT attitude[NUM_DEPTHS];
	VIEWPOINT delta_attitude[NUM_DEPTHS];
	VIEWPOINT unknown_280;
	VIEWPOINT body_inertia_tensor;
	VIEWPOINT inverse_world_inertia_tensor[NUM_DEPTHS];
	VECTOR unknown_440;
	char unknown_450[0x40];
	VECTOR unknown_490;
	char unknown_4a0[0x40];
	VECTOR angular_momentum[NUM_DEPTHS];
	VECTOR angular_velocity[NUM_DEPTHS];
	VECTOR position[NUM_DEPTHS];
	VECTOR velocity[NUM_DEPTHS];
	VECTOR acceleration[NUM_DEPTHS];
} PHYSICS_STATE;

/* a wing; its corners follow from the hinge and the angle */
typedef struct AEROFOIL_STRUCT
{
	int type;
	float area;
	VECTOR normal;
	VECTOR left;
	VECTOR right;
	VECTOR corner_left;
	VECTOR corner_right;
	VECTOR hinge_left;
	VECTOR hinge_right;
	struct AEROFOIL_STRUCT *next;
} AEROFOIL;

typedef struct CAR_PHYSICS_STRUCT
{
	signed char index;
	char unknown_1;
	unsigned char active_flag;
	char unknown_3[0x2];
	unsigned char number_of_wheels;
	char unknown_6[0x6];
	ENTITY *en;
	float mass;
	char unknown_14[0x10];
	AEROFOIL *aerofoils;
	char unknown_28[0x4];
	PHYSICS_STATE *state;
	char unknown_30[0x4];
	VECTOR *position;
	VIEWPOINT *attitude;
	char unknown_3c[0x30];
	VECTOR centre_of_gravity;
	char unknown_7c[0x20];
	CAR_WHEEL_POINT *wheels;
} CAR_PHYSICS;

typedef struct
{
	CAR_PHYSICS *physics;
	int inputs;
	int simulation_mode;
	unsigned char accelerator_and_brake_reversed;
	unsigned char quantized_accelerator_position;
	unsigned char quantized_brake_position;
	unsigned char quantized_hand_brake_position;
	unsigned char quantized_clutch_position;
	signed char gear;
	signed char clutch_disabled;
	signed char quantized_steering_position;
	float digital_accelerator_max;
	float digital_brake_max;
	float combined_accelerator_brake_position;
	float digital_accelerator_position;
	float digital_brake_position;
	float seperate_accelerator_position;
	float seperate_brake_position;
	float accelerator_position;
	float brake_position;
	float hand_brake_position;
	float clutch_position;
	float raw_steering_position;
	float steering_position;
	float steering_return;
	float steering_max;
	int super_start_type;
	float reset_timer;
	float turbo_rpm;
	float delta_turbo_pressure;
	float turbo_pressure;
	float fuel_pipe;
	float fuel_flow;
	float air_flow;
	float mixture;
	float nitro;
	float multiplayer_catchup;
	float super_start_strength;
	float super_start_timer;
	float last_flywheel_rpm;
	float flywheel_power;
	float flywheel_rpm;
	float flywheel_angle;
	float engine_load;
	float clutch_resistance;
	float clutch_power;
	float clutch_rpm;
	float gearbox_resistance;
	float gearbox_power;
	float gearbox_rpm;
	float gearbox_current_gearing;
	float gear_change_timer;
	float brake_resistance;
	float braking_force[NUM_WHEELS];
	float wheel_heading;
	float wheel_resistance;
	float wheel_torque[NUM_WHEELS];
	float speed;
	float slip_streaming_effect;
	VECTOR drag_vector;
	unsigned char ignition;
	unsigned char slide : 1;
	unsigned char slide_fast : 1;
	unsigned char anti_wheelspin : 1;
	unsigned char anti_wheelskid : 1;
	float feedback_force;
	void *object_fader;
	struct
	{
		unsigned char flags : 4;
	} unknown_108;
	VECTOR unknown_10c[4];
	float performance_tuning_values[3];
	float average_speed;
	int average_speed_count;
} CAR_MODEL;

/* the state of every car's drivetrain, also kept for the drawing code; known members only */
typedef struct
{
	VECTOR slip_stream_wind;
	char unknown_10[0x1e0];
	signed char *player_index;
	char unknown_1f4[0xc];
	int controller;
	char unknown_204[0x4];
	int current_vertex;
	int gear;
	int skid_status[NUM_WHEELS];
	char unknown_220[0x4];
	float total_interpolant;
	float offset;
	float flywheel_rpm;
	char unknown_230[0x4];
	float speed;
	char unknown_238[0x4];
	float average_speed;
	float wheel_height[NUM_WHEELS];
	float wheel_heading[NUM_WHEELS];
	float wheel_camber[NUM_WHEELS];
	float wheel_rpm[NUM_WHEELS];
	char unknown_280[0x10];
	struct DATABASE_CAR_STRUCT *car_data;
	DATABASE_SETUP *setup;
	struct DATABASE_CONTROL_STRUCT *control;
	struct DATABASE_BRAKE_STRUCT *brake;
	DATABASE_BODY *body;
	DATABASE_ENGINE *engine;
	DATABASE_GEARBOX *gearbox;
	int unknown_2ac;
	DATABASE_TYRE *tyres[3];
	char unknown_2bc[0x4];
	int unknown_2c0;
	char unknown_2c4[0x1c];
	int backfire;
	int gear_changed;
	char unknown_2e8[0x24];
	unsigned char gameplay_modification_flags[7];
	unsigned char gameplay_modification_overrides[7];
	char unknown_31a[0x2];
} CAR_STATE;

typedef struct
{
	int flags;
	float time;
	char unknown_8[0xb0];
} REPLAY_PLAYER;

typedef struct
{
	int unknown_0[3];
	int mode;
	REPLAY_PLAYER players[6];
} REPLAY;

/* the session's cars, one per player */
typedef struct
{
	char unknown_0[0x1b4];
	ENTITY *cars[2];
} SESSION_CARS;

typedef struct
{
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_CONTROL_STRUCT *inherit_data;
	float steering_angle_scale;
	float steering_speed_scale;
	char unknown_20[0xf8];
	float steering_return_speed;
} DATABASE_CONTROL;

typedef struct
{
	char name[DATABASE_NAME_LENGTH];
	float brake_speed;
	float brake_radius[3];
	float brake_max_force[3];
	float additional_braking;
} DATABASE_BRAKE;

/* the track's length and its width at every vertex */
typedef struct
{
	char unknown_0[0x28];
	float *widths;
	char unknown_2c[0x1c];
	float length;
} TRACK_LENGTH_DATA;

typedef void (*GAMEPLAY_FUNCTION)(ENTITY *car_en);

extern CAR_STATE car_states[];
extern int texture_surface_types[];							/* the surface type of each texture */
extern int get_current_track_surface_type(void);
extern unsigned int get_3d_ground_last_elevation_system_texture(void *terrain_cache);
extern void get_3d_ground_elevation(VECTOR position, int unused, float *height, VECTOR *normal, void *terrain_cache);
extern void get_position_with_offset_on_centre_line(float interpolant, int vertex, float offset, VECTOR *position);
extern void get_3d_skew_matrix(VIEWPOINT *result, VECTOR *v);
extern float *get_tyre_camber_thrust(DATABASE_TYRE *tyre);
extern void call_boost_start_function(ENTITY *en);
extern void call_boost_stop_function(ENTITY *en);
extern void call_boost_use_function(ENTITY *en);
extern void set_model_user_unquantized_inputs(CAR_MODEL *car_model, int unused);
extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;
extern GAMEPLAY_FUNCTION get_gameplay_per_checkpoint_function_ptr(void);
extern void update_car_vibrations(CAR_MODEL *car_model);
extern void playback_quantized_model_user_inputs(CAR_MODEL *car_model);
extern void record_quantized_model_user_inputs(CAR_MODEL *car_model);
extern void calculate_centre_of_mass_and_inertia_tensor(CAR_PHYSICS *physics, int value, ENTITY *en);
extern DATABASE_TYRE *get_car_entity_powered_tyre_data(ENTITY *en);
extern float get_car_offset_from_centre_line(ENTITY *car_en);
extern float get_track_distance_between_car_and_car_ahead(ENTITY *car_en, ENTITY *car_ahead_en);
extern void add_dynamic_force(VECTOR *point, VECTOR *direction, float force, int flags, CAR_PHYSICS *physics);
extern float physics_air_density;
extern float one_over_rigid_body_delta_time;
extern int get_gameflow_gameflow_type(void);
extern void model_clutch_on(CAR_MODEL *car_model, int unused);
extern void model_clutch_off(CAR_MODEL *car_model, int unused);
extern void get_vector_heading_and_pitch(VECTOR *direction, float *heading, float *pitch);
extern float *get_database_control_wheel_input_array(DATABASE_CONTROL *control);
extern void model_clutch_on(CAR_MODEL *car_model, int unused);
extern void model_clutch_off(CAR_MODEL *car_model, int unused);
extern void get_vector_heading_and_pitch(VECTOR *direction, float *heading, float *pitch);
extern float *get_database_control_wheel_input_array(DATABASE_CONTROL *control);
extern int get_gameflow_race_state(void);
extern LINKED_LIST_ELEMENT *get_gameflow_current_track_element(void);
extern ENTITY *get_director_entity(ENTITY *session, int player_index);
extern void get_vector_from_heading(VECTOR *out, float angle);
extern void model_clutch_on(CAR_MODEL *car_model, int unused);
extern void model_clutch_off(CAR_MODEL *car_model, int unused);
extern void get_vector_heading_and_pitch(VECTOR *direction, float *heading, float *pitch);
extern float *get_database_control_wheel_input_array(DATABASE_CONTROL *control);
extern int get_object_fader_active(void *fader);
extern void set_object_fader_active(void *fader, int active);
extern void reinitialise_object_fader(void *fader);
extern void set_object_fader_value(void *fader, float value);
extern void release_object_fader(void *fader);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *v, float length);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);
extern void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern REPLAY *replay;
extern float game_delta_time;
extern float rigid_body_delta_time;							/* the physics time step */
extern float get_interpolated_graph_value(float *array, float index, int last);	/* interpolates between two entries */
extern int get_physics_system_state(void);
extern float *get_database_control_wheel_angle_array(DATABASE_CONTROL *control, float *speed);
extern float *get_database_control_steering_angle_array(DATABASE_CONTROL *control, float *speed);
extern float *get_database_control_steering_speed_array(DATABASE_CONTROL *control, float *speed);
extern float *get_database_control_dpad_input_array(DATABASE_CONTROL *control);
extern float *get_database_control_joypad_input_array(DATABASE_CONTROL *control);
extern float get_vector_pitch(VECTOR *v);
extern void get_vector_from_heading_and_pitch(VECTOR *out, float angle1, float angle2);
extern float normalise_interpolant(float interpolant);
extern int calc_current_vertex(float interpolant, int vertex);
extern void get_tangent_on_centre_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern void *assign_object_fader(ENTITY *en, int type, float fader_duration, float fader_cycles, float fader_min, float fader_max,
	void (*function)(void *data), void *data);
extern void vector_xyzw_interpolate_function(VECTOR *result, VECTOR *v1, VECTOR *v2, float interpolant);
extern int get_replay_mode(void);
extern int get_replay_state(void);
extern int get_replay_player_data_b4(int player);
extern void reset_replay_player(int player);
extern void set_joystick_force(int controller, float force);
extern void add_joystick_force(int controller, float force);
extern void memory_stub_2(int controller);

/* Tuning. */
float model_minimum_grip_ratio = 0.5f;
float model_grip_loss_speed = 0.75f;
float model_grip_recovery_speed = 1.25f;
float model_counter_steer_grip_speed = 0.1f;
float model_accelerator_grip_effect = 0.6f;
float model_slide_steering_input_scale = 1.0f;
float model_slide_steering_fade_velocity = 1.0f;
float model_slide_heading_range = 1.2217305f;
float model_slide_velocity_range = 2.0f;
float model_delta_time = 0.0f;
float model_speed_scale = 1.0f;
float model_engine_load_rate = 0.9994f;
float model_engine_load_steady_effect = 0.7f;
float model_engine_load_slope_effect = 1.0f;
float model_engine_load_delta_rpm_effect = 1.0f;
float model_slide_steering_minimum = 0.6f;
float model_slide_steering_maximum = 1.3f;
float model_surface_drag_distribution = 0.0f;
float car_model_static_wheel_resistance = 5.0f;
float car_model_max_wheel_resistance = 100000.0f;
float car_wheel_peek_traction_longitudinal_slip = 1.1f;
float model_abs_cut_in = 45.0f;
float car_wheel_minimum_longitudinal_slip_before_skid_dust = 0.25f;
float car_wheel_minimum_longitudinal_slip_before_skid_mark = 0.25f;
float car_wheel_minimum_lateral_slip_before_skid_dust = 0.5f;
float car_wheel_minimum_lateral_slip_before_skid_mark = 0.55f;
float model_lift_off_grip_effect = 0.08f;
float super_start_perfect_range = 0.075f;
float super_start_good_range = 0.15f;
float super_start_perfect_strength = 8.0f;
float super_start_perfect_time = 5.0f;
float super_start_low_rpm_strength = 0.0f;
float super_start_low_rpm_time = 0.0f;
float super_start_good_strength = 4.0f;
float super_start_good_time = 4.0f;
float super_start_high_rpm_strength = 0.0f;
float super_start_high_rpm_time = 0.0f;
float super_start_force_scale = 2.5f;
LINKED_LIST *car_model_list = NULL;
char *car_hub_names[NUM_WHEELS] =
{
	"HUB_FRONT_LEFT",
	"HUB_FRONT_RIGHT",
	"HUB_BACK_LEFT",
	"HUB_BACK_RIGHT",
};
char *car_suspension_names[NUM_WHEELS] =
{
	"SUSPENSION_FRONT_LEFT",
	"SUSPENSION_FRONT_RIGHT",
	"SUSPENSION_BACK_LEFT",
	"SUSPENSION_BACK_RIGHT",
};
char *car_suspension_support_names[NUM_WHEELS] =
{
	"SUSPENSION_SUPPORT_LEFT",
	"SUSPENSION_SUPPORT_RIGHT",
	"INVALID",
	"INVALID",
};
float model_differential_power_shift = 0.1f;
float model_differential_preload_shift = 0.1f;

/* the parts and the state of the car being updated */
struct
{
	int driver_player_index;
	int car_player_index;
	ENTITY *car_en;
	struct DATABASE_CAR_STRUCT *car_data;
	DATABASE_SETUP *setup_data;
	DATABASE_CONTROL *control_data;
	DATABASE_BRAKE *brake_data;
	DATABASE_BODY *body_data;
	DATABASE_ENGINE *engine_data;
	DATABASE_GEARBOX *gearbox_data;
	int unknown_28;
	DATABASE_TYRE *tyre_data[3];
	int unknown_38;
	float car_speed;
	VECTOR car_position;
	VECTOR car_velocity;
	VIEWPOINT car_attitude;
} current_model;
float super_start_camera_time[2];
int super_start_camera_flag[2];
void initialise_car_model_system(void);
void deinitialise_car_model_system(void);
void initialise_car_model(CAR_MODEL *car_model, float total_interpolant, float offset, VECTOR *direction, VECTOR *motion_vector);
void integrate_car_model(CAR_MODEL *car_model, VECTOR *position, VECTOR *velocity, VECTOR *acceleration, VECTOR *angular_momentum, VIEWPOINT *attitude, float time);
void reset_car_model_values(CAR_MODEL *car_model);
void set_car_model_position(CAR_MODEL *car_model, VECTOR *position, int above_ground, float height);
void set_car_model_attitude(CAR_MODEL *car_model, VIEWPOINT *attitude, VECTOR *angular_momentum, int on_ground);
void set_car_model_velocity(CAR_MODEL *car_model, VECTOR *motion_vector);
void model_initialise_car_from_database(CAR_MODEL *car_model);
void model_initialise_suspension_from_database(CAR_MODEL *car_model);
void clear_car_model_inputs(CAR_MODEL *car_model);
CAR_MODEL *create_car_model(ENTITY *en, CAR_PHYSICS *physics);
void destroy_car_model(void *data);
void destroy_all_car_models(void);
void update_car_model(int iteration);
void model_update_safety_checks(CAR_MODEL *car_model);
void update_super_start(CAR_MODEL *car_model);
void model_input_system(CAR_MODEL *car_model, REPLAY_PLAYER *inputs, float *accelerator, float *clutch, signed char *gear, float *brake, float *hand_brake, float *steering);
void model_ignition_system(float fuel_mass, float *flywheel_rpm, float *accelerator, unsigned char *ignition);
void model_aspiration_system(CAR_MODEL *car_model, float flywheel_rpm, float *air_flow, float *turbo_rpm, float *turbo_pressure, float engine_load);
void model_fueling_system(CAR_MODEL *car_model, float accelerator, float flywheel_rpm, float air_flow, int current_gear, float clutch_position, float *fuel_mass, float *fuel_flow, float *fuel_pipe, float *mixture, VECTOR *position, VECTOR *velocity);
void model_engine_system(CAR_MODEL *car_model, DATABASE_ENGINE *engine, float mixture, float clutch_resistance, float *flywheel_power, float *flywheel_rpm);
void model_clutch_system(CAR_MODEL *car_model, float clutch, float *flywheel_power, float *flywheel_rpm, float gearbox_resistance, float *clutch_power, float *clutch_rpm, float *clutch_resistance);
void model_gearbox_system(CAR_MODEL *car_model, float *clutch_power, float *clutch_rpm, int gear, float brake_resistance, float wheel_resistance, float *gearbox_power, float *gearbox_rpm, float *gearbox_resistance);
void model_suspension_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
void model_anti_roll_and_dive_system(CAR_MODEL *car_model);
void model_steering_input_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
void model_steering_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
void model_limited_slip_differential(CAR_MODEL *car_model, float *gearbox_power, float *wheel_torque);
void model_brake_system(CAR_MODEL *car_model, float brake, float hand_brake, float *braking_force, float *brake_resistance);
void model_tyre_contact_patch(CAR_MODEL *car_model);
void model_tyre_system(CAR_MODEL *car_model, float *wheel_torque, float *gearbox_rpm, float *braking_force, float *wheel_resistance);
void model_wheel_skid_status(CAR_MODEL *car_model);
void model_traction_system(CAR_MODEL *car_model);
float model_aerodynamics_system(int iteration, CAR_MODEL *car_model, VECTOR *velocity, int apply_forces_flag);
int car_model_automatic_gearbox(CAR_MODEL *car_model, int model_inputs, float this_rpm, int current_gear);
void move_steering_towards(CAR_MODEL *car_model, float target, float *heading, float *delta, float speed, float car_speed, float time);
float get_model_engine_power(DATABASE_ENGINE *engine, float rpm);
int get_car_controller_type(ENTITY *en);
float get_car_model_throttle_position_for_given_acceleration(CAR_MODEL *car_model, float acceleration);
float get_car_model_camera_shake_additional_height(CAR_MODEL *car_model);
void model_calculate_wheel_spacing(CAR_MODEL *car_model);
float model_calculate_steady_state_load(CAR_MODEL *car_model);
float model_calculate_slope_load(CAR_MODEL *car_model);
float model_calculate_delta_rpm_load(CAR_MODEL *car_model);
void update_car_model_grip(CAR_MODEL *car_model);
void update_multiplayer_catchup(void);
float get_model_delta_time(void);
void set_model_delta_time(float time);
LINKED_LIST *get_car_model_list(void);
int get_car_model_drive_type(CAR_MODEL *car_model);
int check_powered_wheels_have_traction(CAR_MODEL *car_model);
void set_car_model_performance_tuning_value(CAR_MODEL *car_model, int type, float value);
float get_car_model_performance_tuning_value(CAR_MODEL *car_model, int type);
void set_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type, int flag);
int get_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type);
void set_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type, int flag);
int get_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type);
float get_car_wheel_longitudinal_slip_value(CAR_MODEL *car_model, int wheel);
float get_car_wheel_lateral_slip_value(CAR_MODEL *car_model, int wheel);
float get_model_max_wheel_angle(DATABASE_CONTROL *control, float speed);
float get_model_max_steering_angle(DATABASE_CONTROL *control, float speed);
float get_model_max_steering_speed(DATABASE_CONTROL *control, float speed);
float get_model_dpad_steering_input(DATABASE_CONTROL *control, float input);
float get_model_joypad_steering_input(DATABASE_CONTROL *control, float input);
void set_car_model_simulation_mode(CAR_MODEL *car_model, int mode);
int get_car_model_simulation_mode(CAR_MODEL *car_model);
int get_car_model_automatic_gearbox_enabled(CAR_MODEL *car_model);
int get_car_model_traction_control_enabled(CAR_MODEL *car_model);
int get_car_model_anti_lock_brakes_enabled(CAR_MODEL *car_model);
void fade_out_car_model(int *index);
void reset_car_model_event(void *data);
void reset_car_model(CAR_MODEL *car_model, float total_interpolant, float offset);
void stop_car_model(CAR_MODEL *car_model);
int set_body_mounting_angle(DATABASE_BODY *body, int type, float angle);
int get_body_mounting_angle(DATABASE_BODY *body, int type, float *angle);
void output_model_values_to_entity(CAR_MODEL *car_model);
void start_car_model_super_start(CAR_MODEL *car_model, int type);
void model_update_force_feedback(CAR_MODEL *car_model);
void add_force_feedback_force(CAR_MODEL *car_model, float left, float right, int type);
void update_force_feedback_force(CAR_MODEL *car_model);
int get_car_model_moving(CAR_MODEL *car_model);


// FUNCTION: 0x50b3f0
void initialise_car_model_system(void)
{
	car_model_list = create_linked_list("Car Model", sizeof(CAR_MODEL), destroy_car_model, 1, 0, 0, 0);
	reset_log_file(LOG_FILE);
}

// FUNCTION: 0x50b430
void deinitialise_car_model_system(void)
{
	int loop;

	destroy_linked_list(car_model_list);
	car_model_list = NULL;
	for (loop = 0; loop < 2; loop++)
	{
		memory_stub_2(loop);
		add_joystick_force(loop, 0.0f);
	}
}

// FUNCTION: 0x50b460
void initialise_car_model(CAR_MODEL *car_model, float total_interpolant, float offset, VECTOR *direction, VECTOR *motion_vector)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);
	int wheel_loop;
	int depth_loop;
	int current_vertex;
	float y_terrain_elevation;
	float normalised_interpolant;
	VECTOR new_position;
	VIEWPOINT attitude;

	reset_car_model_values(car_model);
	normalised_interpolant = normalise_interpolant(total_interpolant);
	current_vertex = calc_current_vertex(normalised_interpolant, 0);
	CAR_DATA(car_model)->total_interpolant = total_interpolant;
	CAR_DATA(car_model)->interpolant = normalised_interpolant;
	CAR_DATA(car_model)->previous_total_interpolant = total_interpolant;
	CAR_DATA(car_model)->previous_interpolant = normalised_interpolant;
	CAR_DATA(car_model)->current_vertex = current_vertex;
	car->offset = normalised_interpolant;
	car->current_vertex = current_vertex;
	car->total_interpolant = total_interpolant;
	get_position_with_offset_on_centre_line(normalised_interpolant, current_vertex, offset, &new_position);
	set_car_model_position(car_model, &new_position, 1, 0.0f);
	set_zero_matrix(&attitude);
	attitude.zv.x = 0.0f;
	attitude.zv.y = 0.0f;
	attitude.zv.z = 1.0f;
	attitude.zv.w = 0.0f;
	if (direction)
		vector_xyz_normalise_given_magnitude_function(&attitude.zv, direction, 1.0f);
	set_car_model_attitude(car_model, &attitude, NULL, 1);
	if (motion_vector)
		set_car_model_velocity(car_model, motion_vector);
	for (wheel_loop = 0; wheel_loop < 14; wheel_loop++)
	{
		if (car_model->physics->wheels[wheel_loop].wheel)
			for (depth_loop = 0; depth_loop < NUM_DEPTHS; depth_loop++)
				car_model->physics->wheels[wheel_loop].position[depth_loop].y = 0.0f;
		car_model->physics->wheels[wheel_loop].active = 1;
		car_model->physics->wheels[wheel_loop].previous_height = car_model->physics->wheels[wheel_loop].height;
		car_model->physics->wheels[wheel_loop].penetration = 0.0f;
		car_model->physics->wheels[wheel_loop].world_position.x = car_model->physics->wheels[wheel_loop].offset.x + car_model->physics->position->x;
		car_model->physics->wheels[wheel_loop].world_position.y = car_model->physics->wheels[wheel_loop].offset.y + car_model->physics->position->y;
		car_model->physics->wheels[wheel_loop].world_position.z = car_model->physics->wheels[wheel_loop].offset.z + car_model->physics->position->z;
		car_model->physics->wheels[wheel_loop].world_position.w = car_model->physics->wheels[wheel_loop].offset.w + car_model->physics->position->w;
		get_3d_ground_elevation(car_model->physics->wheels[wheel_loop].world_position, 0, &y_terrain_elevation, &car_model->physics->wheels->normal, car_model->physics->wheels->terrain_cache);
		car_model->physics->wheels[wheel_loop].world_position.y = y_terrain_elevation;
		car_model->physics->wheels[wheel_loop].up_position.x = car_model->physics->wheels[wheel_loop].world_position.x + car_model->physics->attitude->zv.x;
		car_model->physics->wheels[wheel_loop].up_position.y = car_model->physics->wheels[wheel_loop].world_position.y + car_model->physics->attitude->zv.y;
		car_model->physics->wheels[wheel_loop].up_position.z = car_model->physics->wheels[wheel_loop].world_position.z + car_model->physics->attitude->zv.z;
		car_model->physics->wheels[wheel_loop].up_position.w = car_model->physics->wheels[wheel_loop].world_position.w + car_model->physics->attitude->zv.w;
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].last_normal, car_model->physics->wheels[wheel_loop].normal);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_world_position, car_model->physics->wheels[wheel_loop].world_position);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_normal, car_model->physics->wheels[wheel_loop].normal);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_up, car_model->physics->attitude->zv);
	}
	output_model_values_to_entity(car_model);
	{
		void *instance_viewpoint = (char *)CAR_DATA(car_model)->instance + 0x10;

		memcpy(instance_viewpoint, &CAR_DATA(car_model)->viewpoint, sizeof(VIEWPOINT));
	}
	model_calculate_wheel_spacing(car_model);
}

// FUNCTION: 0x50b930
void integrate_car_model(CAR_MODEL *car_model, VECTOR *position, VECTOR *velocity, VECTOR *acceleration, VECTOR *angular_momentum, VIEWPOINT *attitude, float time)
{
	VECTOR angular_velocity;
	VIEWPOINT world_inertia_tensor;
	VIEWPOINT skew_matrix;
	VIEWPOINT delta_attitude;
	int loop;

	VECTOR_ADD_SCALED(*velocity, *acceleration, time);
	VECTOR_ADD_SCALED(*position, *velocity, time);
	multiply_3d_matrix_matrix(&world_inertia_tensor, &car_model->physics->state->body_inertia_tensor, attitude);
	multiply_3d_matrix_transpose_matrix(&car_model->physics->state->inverse_world_inertia_tensor[0], attitude, &world_inertia_tensor);
	multiply_3d_matrix_vector(&angular_velocity, &car_model->physics->state->inverse_world_inertia_tensor[0], angular_momentum);
	get_3d_skew_matrix(&skew_matrix, &angular_velocity);
	multiply_3d_matrix_matrix(&delta_attitude, &skew_matrix, attitude);
	if (car_model) { }
	VECTOR_ADD_SCALED(attitude->xv, delta_attitude.xv, time);
	VECTOR_ADD_SCALED(attitude->yv, delta_attitude.yv, time);
	VECTOR_ADD_SCALED(attitude->zv, delta_attitude.zv, time);
	VECTOR_COPY(car_model->physics->state->position[0], *position);
	set_car_model_attitude(car_model, attitude, angular_momentum, 0);
	for (loop = 0; loop < NUM_DEPTHS; loop++)
	{
		VECTOR_COPY(car_model->physics->state->velocity[loop], *velocity);
	}
	output_model_values_to_entity(car_model);
}

// FUNCTION: 0x50bb40
void reset_car_model_values(CAR_MODEL *car_model)
{
	DATABASE_GEARBOX *gearbox;

	gearbox = CAR_DATABASE(car_model)->gearbox;
	car_model->inputs = 1;
	car_model->accelerator_and_brake_reversed = 0;
	car_model->quantized_accelerator_position = 0;
	car_model->quantized_brake_position = 0;
	car_model->quantized_hand_brake_position = 0;
	car_model->quantized_clutch_position = 0;
	car_model->gear = 0;
	car_model->clutch_disabled = 0;
	car_model->quantized_steering_position = 0;
	car_model->digital_accelerator_max = 0.0f;
	car_model->digital_brake_max = 0.0f;
	car_model->combined_accelerator_brake_position = 0.0f;
	car_model->digital_accelerator_position = 0.0f;
	car_model->seperate_accelerator_position = 0.0f;
	car_model->digital_brake_position = 0.0f;
	car_model->seperate_brake_position = 0.0f;
	car_model->accelerator_position = 0.0f;
	car_model->brake_position = 0.0f;
	car_model->hand_brake_position = 0.0f;
	car_model->clutch_position = 0.0f;
	car_model->raw_steering_position = 0.0f;
	car_model->steering_position = 0.0f;
	car_model->steering_return = 0.0f;
	car_model->steering_max = 0.0f;
	car_model->super_start_type = 0;
	car_model->reset_timer = 5.0f;
	car_model->turbo_rpm = 0.0f;
	car_model->turbo_pressure = 0.0f;
	car_model->fuel_pipe = 0.0f;
	car_model->fuel_flow = 0.0f;
	car_model->air_flow = 0.0f;
	car_model->mixture = 0.0f;
	car_model->nitro = 0.0f;
	car_model->multiplayer_catchup = 0.0f;
	car_model->super_start_strength = 0.0f;
	car_model->super_start_timer = 0.0f;
	car_model->last_flywheel_rpm = 0.0f;
	car_model->flywheel_power = 0.0f;
	car_model->flywheel_rpm = 0.0f;
	car_model->flywheel_angle = 0.0f;
	car_model->engine_load = 0.0f;
	car_model->clutch_resistance = 0.0f;
	car_model->clutch_power = 0.0f;
	car_model->clutch_rpm = 0.0f;
	car_model->gearbox_resistance = 0.0f;
	car_model->gearbox_power = 0.0f;
	car_model->gearbox_rpm = 0.0f;
	car_model->gearbox_current_gearing = 0.0f;
	car_model->gear_change_timer = gearbox->clutch_speed;
	car_model->brake_resistance = 0.0f;
	memset(car_model->braking_force, 0, sizeof(car_model->braking_force));
	car_model->wheel_heading = 0.0f;
	car_model->wheel_resistance = 0.0f;
	memset(car_model->wheel_torque, 0, sizeof(car_model->wheel_torque));
	car_model->speed = 0.0f;
	car_model->slip_streaming_effect = 0.0f;
	VECTOR_SET(car_model->drag_vector, 0.0f);
	car_model->ignition = 1;
	car_model->slide = 1;
	car_model->slide_fast = 1;
	car_model->anti_wheelspin = 1;
	car_model->anti_wheelskid = 1;
	car_model->feedback_force = 0.0f;
	car_model->performance_tuning_values[2] = 1.0f;
	car_model->performance_tuning_values[1] = 1.0f;
	car_model->unknown_108.flags = 0;
	VECTOR_SET(car_model->physics->state->acceleration[0], 0.0f);
	VECTOR_SET(car_model->physics->state->unknown_490, 0.0f);
	VECTOR_SET(car_model->physics->state->angular_velocity[0], 0.0f);
	VECTOR_SET(car_model->physics->state->angular_momentum[0], 0.0f);
	VECTOR_SET(car_model->physics->state->unknown_440, 0.0f);
}

// FUNCTION: 0x50beb0
void set_car_model_position(CAR_MODEL *car_model, VECTOR *position, int above_ground, float height)
{
	int texture_id;
	int surface_type;
	int wheel_loop;
	int index;
	VECTOR normal;
	float y_terrain_elevation;
	int depth_loop;

	for (wheel_loop = 0; wheel_loop < car_model->physics->number_of_wheels; wheel_loop++)
	{
		car_model->physics->wheels[wheel_loop].active = 1;
		car_model->physics->wheels[wheel_loop].previous_height = car_model->physics->wheels[wheel_loop].height;
		car_model->physics->wheels[wheel_loop].penetration = 0.0f;
		car_model->physics->wheels[wheel_loop].world_position.x = car_model->physics->wheels[wheel_loop].offset.x + position->x;
		car_model->physics->wheels[wheel_loop].world_position.y = car_model->physics->wheels[wheel_loop].offset.y + position->y;
		car_model->physics->wheels[wheel_loop].world_position.z = car_model->physics->wheels[wheel_loop].offset.z + position->z;
		car_model->physics->wheels[wheel_loop].world_position.w = car_model->physics->wheels[wheel_loop].offset.w + position->w;
		get_3d_ground_elevation(car_model->physics->wheels[wheel_loop].world_position, 0, &y_terrain_elevation, &car_model->physics->wheels->normal, car_model->physics->wheels->terrain_cache);
		car_model->physics->wheels[wheel_loop].world_position.y = y_terrain_elevation;
		car_model->physics->wheels[wheel_loop].up_position.x = car_model->physics->wheels[wheel_loop].world_position.x + car_model->physics->attitude->zv.x;
		car_model->physics->wheels[wheel_loop].up_position.y = car_model->physics->wheels[wheel_loop].world_position.y + car_model->physics->attitude->zv.y;
		car_model->physics->wheels[wheel_loop].up_position.z = car_model->physics->wheels[wheel_loop].world_position.z + car_model->physics->attitude->zv.z;
		car_model->physics->wheels[wheel_loop].up_position.w = car_model->physics->wheels[wheel_loop].world_position.w + car_model->physics->attitude->zv.w;
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].last_normal, car_model->physics->wheels[wheel_loop].normal);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_world_position, car_model->physics->wheels[wheel_loop].world_position);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_normal, car_model->physics->wheels[wheel_loop].normal);
		VECTOR_COPY(car_model->physics->wheels[wheel_loop].previous_up, car_model->physics->attitude->zv);
		texture_id = get_3d_ground_last_elevation_system_texture(car_model->physics->wheels[wheel_loop].terrain_cache);
		car_model->physics->wheels[wheel_loop].texture_id = texture_id;
		if (OBJECT_3D_ID_VALID(car_model->physics->wheels[wheel_loop].texture_id))
		{
			car_model->physics->wheels[wheel_loop].texture_index = car_model->physics->wheels[wheel_loop].texture_id >> 16;
			index = car_model->physics->wheels[wheel_loop].texture_index;
			car_model->physics->wheels[wheel_loop].surface_type = texture_surface_types[index];
		}
		else
		{
			car_model->physics->wheels[wheel_loop].surface_type = get_current_track_surface_type();
		}
	}
	get_3d_ground_elevation(*position, 0, &y_terrain_elevation, &normal, car_model->physics->wheels[4].terrain_cache);
	position->y = y_terrain_elevation;
	if (above_ground)
		position->y += 0.5f;
	position->y += height;
	for (depth_loop = 0; depth_loop < NUM_DEPTHS; depth_loop++)
	{
		VECTOR_COPY(car_model->physics->state->position[depth_loop], *position);
	}
}

// FUNCTION: 0x50c300
void set_car_model_attitude(CAR_MODEL *car_model, VIEWPOINT *attitude, VECTOR *angular_momentum, int on_ground)
{
	int loop;

	if (on_ground)
	{
		attitude->yv.x = car_model->physics->wheels[0].last_normal.x;
		attitude->yv.y = car_model->physics->wheels[0].last_normal.y;
		attitude->yv.z = car_model->physics->wheels[0].last_normal.z;
		attitude->yv.w = car_model->physics->wheels[0].last_normal.w;
		vector_xyz_cross_product_function(&attitude->xv, &attitude->yv, &attitude->zv);
		vector_xyz_cross_product_function(&attitude->zv, &attitude->xv, &attitude->yv);
	}
	for (loop = 0; loop < NUM_DEPTHS; loop++)
	{
		car_model->physics->state->attitude[loop].xv.x = attitude->xv.x;
		car_model->physics->state->attitude[loop].xv.y = attitude->xv.y;
		car_model->physics->state->attitude[loop].xv.z = attitude->xv.z;
		car_model->physics->state->attitude[loop].xv.w = attitude->xv.w;
		car_model->physics->state->attitude[loop].yv.x = attitude->yv.x;
		car_model->physics->state->attitude[loop].yv.y = attitude->yv.y;
		car_model->physics->state->attitude[loop].yv.z = attitude->yv.z;
		car_model->physics->state->attitude[loop].yv.w = attitude->yv.w;
		car_model->physics->state->attitude[loop].zv.x = attitude->zv.x;
		car_model->physics->state->attitude[loop].zv.y = attitude->zv.y;
		car_model->physics->state->attitude[loop].zv.z = attitude->zv.z;
		car_model->physics->state->attitude[loop].zv.w = attitude->zv.w;
		car_model->physics->state->attitude[loop].xv.w = 0.0f;
		car_model->physics->state->attitude[loop].yv.w = 0.0f;
		car_model->physics->state->attitude[loop].zv.w = 0.0f;
		set_zero_matrix(&car_model->physics->state->delta_attitude[loop]);
		if (angular_momentum)
		{
			car_model->physics->state->angular_momentum[loop].x = angular_momentum->x;
			car_model->physics->state->angular_momentum[loop].y = angular_momentum->y;
			car_model->physics->state->angular_momentum[loop].z = angular_momentum->z;
			car_model->physics->state->angular_momentum[loop].w = angular_momentum->w;
			multiply_3d_matrix_vector(&car_model->physics->state->angular_velocity[loop],
				&car_model->physics->state->inverse_world_inertia_tensor[loop], angular_momentum);
		}
	}
}

// FUNCTION: 0x50c4e0
void set_car_model_velocity(CAR_MODEL *car_model, VECTOR *motion_vector)
{
	int loop;
	float flywheel_rpm;
	DATABASE_SETUP *car_setup = CAR_DATABASE(car_model)->setup;
	float wheel_rpm;
	int current_gear;
	float speed;
	DATABASE_ENGINE *engine = CAR_DATABASE(car_model)->engine;
	float rpm;
	PHYSICS_STATE *state;

	state = car_model->physics->state;
	speed = vector_xyz_dot_product_function(motion_vector, &state->attitude[0].zv);
	for (loop = 0; loop < NUM_DEPTHS; loop++)
	{
		car_model->physics->state->velocity[loop].x = motion_vector->x;
		car_model->physics->state->velocity[loop].y = motion_vector->y;
		car_model->physics->state->velocity[loop].z = motion_vector->z;
		car_model->physics->state->velocity[loop].w = motion_vector->w;
	}
	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		int axle;

		axle = AXLE(loop);
		wheel_rpm = DATABASE_TYRES(CAR_DATABASE(car_model))[axle]->one_over_radius / TWO_PI * speed * 60.0f;
		car_model->physics->wheels[loop].wheel->rpm = wheel_rpm;
	}
	flywheel_rpm = 0.0f;
	wheel_rpm = get_car_entity_powered_tyre_data(car_model->physics->en)->one_over_radius / TWO_PI * speed;
	wheel_rpm = wheel_rpm * 60.0f;
	current_gear = car_setup->number_of_gears - 1;
	if (wheel_rpm < 0.0f)
	{
		current_gear = 0;
		flywheel_rpm = car_setup->gearing[1] * car_setup->gearing[1];
		flywheel_rpm *= (float)fabs(wheel_rpm);
	}
	else
	{
		while (current_gear > 2)
		{
			flywheel_rpm = car_setup->gearing[1] * car_setup->gearing[current_gear] * wheel_rpm;
			if (flywheel_rpm > engine->peak_power_rpm)
				break;
			current_gear--;
		}
	}
	car_model->gear = current_gear - 1;
	car_model->gearbox_current_gearing = car_setup->gearing[car_model->gear + 1] * car_setup->gearing[1];
	car_model->flywheel_rpm = flywheel_rpm;
	car_model->clutch_rpm = flywheel_rpm;
	car_model->gearbox_rpm = wheel_rpm;
}

// FUNCTION: 0x50c690
void model_initialise_car_from_database(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);
	DATABASE_GEARBOX *gearbox = car->gearbox;

	car_model->gear = 0;
	car_model->clutch_resistance = 0.0f;
	car_model->gearbox_resistance = 0.0f;
	car_model->brake_resistance = 0.0f;
	car_model->wheel_resistance = 0.0f;
	switch (gearbox->drive_type)
	{
		case 1:
			car_model->physics->wheels[0].wheel->powered = 1;
			car_model->physics->wheels[1].wheel->powered = 1;
			car_model->physics->wheels[2].wheel->powered = 0;
			car_model->physics->wheels[3].wheel->powered = 0;
			break;
		case 3:
			car_model->physics->wheels[0].wheel->powered = 1;
			car_model->physics->wheels[1].wheel->powered = 1;
			car_model->physics->wheels[2].wheel->powered = 1;
			car_model->physics->wheels[3].wheel->powered = 1;
			break;
		case 2:
			car_model->physics->wheels[0].wheel->powered = 0;
			car_model->physics->wheels[1].wheel->powered = 0;
			car_model->physics->wheels[2].wheel->powered = 1;
			car_model->physics->wheels[3].wheel->powered = 1;
			break;
		default:
#line 1272 "\fr3\source\model\model.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("MODEL: invalid drive type");
			break;
	}
	calculate_centre_of_mass_and_inertia_tensor(car_model->physics, car->unknown_2c0, car_model->physics->en);
}

// FUNCTION: 0x50c850
void model_initialise_suspension_from_database(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);
	DATABASE_SETUP *car_setup = car->setup;
	int loop;
	int index;

	model_calculate_wheel_spacing(car_model);
	for (loop = 0; loop <= 3; loop++)
	{
		int axle = AXLE(loop);

		car_model->physics->wheels[loop].wheel->position.y += 0.3f;
		for (index = 0; index < NUM_DEPTHS; index++)
		{
			car_model->physics->wheels[loop].wheel->compression_length[index] = car_model->physics->wheels[loop].wheel->position.y - SETUP(car_setup->suspension_natural_length, axle);
			car_model->physics->wheels[loop].wheel->compression[index] = 0.0f;
			car_model->physics->wheels[loop].position[index].y = 0.0f;
		}
	}
	for (loop = NUM_WHEELS; loop < NUM_WHEELS + 6; loop++)
	{
		for (index = 0; index < NUM_DEPTHS; index++)
		{
			int axle = AXLE(loop - NUM_WHEELS);

			car_model->physics->wheels[loop].position[index].y += SETUP(car_setup->car_ground_clearance, axle);
		}
	}
}

// FUNCTION: 0x50c9d0
void clear_car_model_inputs(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	car_model->inputs = 1;
	car_model->steering_position = 0.0f;
	car_model->accelerator_position = 0.0f;
	car_model->brake_position = 0.0f;
	car_model->hand_brake_position = 0.0f;
	car_model->clutch_position = 1.0f;
	car_model->digital_accelerator_position = 0.0f;
	car_model->digital_brake_position = 0.0f;
	car_model->combined_accelerator_brake_position = 0.0f;
	car_model->seperate_accelerator_position = 0.0f;
	car_model->seperate_brake_position = 0.0f;
	car_model->accelerator_and_brake_reversed = 0;
	memory_stub_2(car->controller);
	set_joystick_force(car->controller, 0.0f);
	reset_replay_player(car_model->physics->index);
}

// FUNCTION: 0x50ca70
CAR_MODEL *create_car_model(ENTITY *en, CAR_PHYSICS *physics)
{
	LINKED_LIST_ELEMENT *list_element;
	CAR_MODEL *car_model;
	float offset;
	float total_interpolant;

	log_printf(LOG_FILE, "Creating car");
	list_element = create_linked_list_element(car_model_list, physics->index, 0, 0);
	insert_linked_list_element_into_linked_list(list_element, car_model_list, NULL);
	car_model = (CAR_MODEL *)(list_element + 1);
	memset(car_model, 0, sizeof(CAR_MODEL));
	car_model->simulation_mode = 1;
	if (((CAR_ENTITY *)en->data)->control_type == CONTROL_TYPE_PLAYER && get_driver_profile_driving_model() == 2)
		car_model->simulation_mode = 2;
	car_model->physics = physics;
	physics->en = en;
	model_initialise_car_from_database(car_model);
	model_initialise_suspension_from_database(car_model);
	total_interpolant = ((CAR_ENTITY *)en->data)->total_interpolant;
	offset = get_car_offset_from_centre_line(en);
	initialise_car_model(car_model, total_interpolant, offset, &((CAR_ENTITY *)en->data)->viewpoint.zv, NULL);
	return car_model;
}

// FUNCTION: 0x50cb30
void destroy_car_model(void *data)
{
	CAR_MODEL *car_model = data;
	ENTITY *en;

	log_printf(LOG_FILE, "Destroying car");
	en = car_model->physics->en;
	if (en)
		((CAR_ENTITY *)en->data)->car_model = NULL;
}

// FUNCTION: 0x50cb60
void destroy_all_car_models(void)
{
	LINKED_LIST_ELEMENT *list_element = car_model_list->first_element;

	while (list_element)
	{
		destroy_linked_list_element(list_element);
		list_element = car_model_list->first_element;
	}
}

// FUNCTION: 0x50cb80
void update_car_model(int iteration)
{
	LINKED_LIST_ELEMENT *list_element;

	set_model_delta_time(game_delta_time);
	for (list_element = car_model_list->first_element; list_element; list_element = list_element->next)
	{
		CAR_MODEL *car_model = (CAR_MODEL *)(list_element + 1);
		ENTITY *en;

		en = car_model->physics->en;
		if (car_model->physics->active_flag)
		{
			float fuel_mass = 100.0f;
			ENTITY *driver = fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR);
			CAR_STATE *car;
			int player_index;

			car = CAR_STATE_PTR(car_model->physics->index);
			current_model.car_en = car_model->physics->en;
			current_model.driver_player_index = ((DRIVER_ENTITY *)driver->data)->player_index;
			player_index = *car->player_index;
			current_model.car_player_index = player_index;
			current_model.car_position.x = car_model->physics->state->position[0].x;
			current_model.car_position.y = car_model->physics->state->position[0].y;
			current_model.car_position.z = car_model->physics->state->position[0].z;
			current_model.car_position.w = car_model->physics->state->position[0].w;
			current_model.car_velocity.x = car_model->physics->state->velocity[0].x;
			current_model.car_velocity.y = car_model->physics->state->velocity[0].y;
			current_model.car_velocity.z = car_model->physics->state->velocity[0].z;
			current_model.car_velocity.w = car_model->physics->state->velocity[0].w;
			copy_matrix(&current_model.car_attitude, &car_model->physics->state->attitude[0]);
			current_model.car_data = car->car_data;
			current_model.engine_data = car->engine;
			current_model.gearbox_data = car->gearbox;
			current_model.setup_data = car->setup;
			current_model.body_data = car->body;
			current_model.brake_data = (DATABASE_BRAKE *)car->brake;
			current_model.control_data = (DATABASE_CONTROL *)car->control;
			current_model.tyre_data[1] = car->tyres[1];
			current_model.tyre_data[2] = car->tyres[2];
			current_model.car_speed = car->speed;
			if (!iteration)
			{
				model_update_safety_checks(car_model);
				playback_quantized_model_user_inputs(car_model);
				model_input_system(car_model, (REPLAY_PLAYER *)(current_model.car_player_index * sizeof(REPLAY_PLAYER) + (char *)replay->players), &car_model->accelerator_position, &car_model->clutch_position,
					&car_model->gear, &car_model->brake_position, &car_model->hand_brake_position, &car_model->steering_position);
				record_quantized_model_user_inputs(car_model);
				update_super_start(car_model);
			}
			if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
				update_car_model_grip(car_model);
			car_model->average_speed *= car_model->average_speed_count;
			car_model->average_speed_count++;
			car_model->average_speed += car_model->speed;
			car_model->average_speed /= car_model->average_speed_count;
			if (!iteration)
			{
				model_ignition_system(fuel_mass, &car_model->flywheel_rpm, &car_model->accelerator_position, &car_model->ignition);
				model_aspiration_system(car_model, car_model->flywheel_rpm, &car_model->air_flow, &car_model->turbo_rpm, &car_model->turbo_pressure, car_model->engine_load);
				model_fueling_system(car_model, car_model->accelerator_position, car_model->flywheel_rpm, car_model->air_flow, car_model->gear, car_model->clutch_position,
					&fuel_mass, &car_model->fuel_flow, &car_model->fuel_pipe, &car_model->mixture, &current_model.car_position, &current_model.car_velocity);
				model_engine_system(car_model, current_model.engine_data, car_model->mixture, car_model->clutch_resistance, &car_model->flywheel_power, &car_model->flywheel_rpm);
				model_clutch_system(car_model, car_model->clutch_position, &car_model->flywheel_power, &car_model->flywheel_rpm, car_model->gearbox_resistance,
					&car_model->clutch_power, &car_model->clutch_rpm, &car_model->clutch_resistance);
				if (get_gameplay_per_checkpoint_function_ptr())
					get_gameplay_per_checkpoint_function_ptr()(current_model.car_en);
				model_gearbox_system(car_model, &car_model->clutch_power, &car_model->clutch_rpm, car_model->gear, car_model->brake_resistance, car_model->wheel_resistance,
					&car_model->gearbox_power, &car_model->gearbox_rpm, &car_model->gearbox_resistance);
				model_suspension_system(car_model, car_model->steering_position, &car_model->steering_position);
				model_anti_roll_and_dive_system(car_model);
				model_steering_input_system(car_model, car_model->steering_position, &car_model->wheel_heading);
				model_steering_system(car_model, car_model->steering_position, &car_model->wheel_heading);
				model_limited_slip_differential(car_model, &car_model->gearbox_power, car_model->wheel_torque);
			}
			set_model_delta_time(rigid_body_delta_time);
			model_brake_system(car_model, car_model->brake_position, car_model->hand_brake_position, car_model->braking_force, &car_model->brake_resistance);
			set_model_delta_time(game_delta_time);
			if (!iteration)
				model_tyre_contact_patch(car_model);
			set_model_delta_time(rigid_body_delta_time);
			model_tyre_system(car_model, car_model->wheel_torque, &car_model->gearbox_rpm, car_model->braking_force, &car_model->wheel_resistance);
			set_model_delta_time(game_delta_time);
			if (!iteration)
			{
				model_wheel_skid_status(car_model);
				model_traction_system(car_model);
				model_aerodynamics_system(iteration, car_model, &current_model.car_velocity, 1);
			}
		}
		output_model_values_to_entity(car_model);
		if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER && get_physics_system_state() == 6)
		{
			update_car_vibrations(car_model);
			model_update_force_feedback(car_model);
			update_force_feedback_force(car_model);
		}
	}
}

// FUNCTION: 0x50d000
void model_update_safety_checks(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(current_model.car_player_index);
	CAR_WHEEL_POINT *wheels = car_model->physics->wheels;
	int wheel_collided_count = 0;
	int wheel_loop;
	int upside_down;

	for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
	{
		if (wheels[wheel_loop].contact)
			wheel_collided_count++;
	}
	upside_down = 0;
	if (wheel_collided_count <= 2 && (float)fabs(car->speed) < 5.0f)
	{
		float roll = (float)atan2(-current_model.car_attitude.xv.y, current_model.car_attitude.yv.y);

		roll = DEG(roll);
		if ((float)fabs(roll) > 20.0f)
		{
			upside_down = 1;
			if (!car_model->object_fader)
				car_model->object_fader = assign_object_fader(current_model.car_en, 1, 5.0f, 5.0f, 0.2f, 1.0f, reset_car_model_event, car_model);
			else if (!get_object_fader_active(car_model->object_fader))
			{
				reinitialise_object_fader(car_model->object_fader);
				set_object_fader_active(car_model->object_fader, 1);
			}
		}
	}
	if (!upside_down && car_model->object_fader)
	{
		set_object_fader_value(car_model->object_fader, 1.0f);
		release_object_fader(car_model->object_fader);
		car_model->object_fader = NULL;
	}
	if (car_model->digital_accelerator_position > 0.0f || car_model->digital_accelerator_position > 0.0f)
		car_model->combined_accelerator_brake_position = 0.0f;
}

// FUNCTION: 0x50d160
void update_super_start(CAR_MODEL *car_model)
{
	VECTOR motion_vector;
	float force;
	float abs_dot;
	int index;
	float t_value;
	float difference;
	float dot;
	ENTITY *en;
	int state;
	int wheel_loop;

	car_model->slide = 0;
	car_model->slide_fast = 0;
	if (current_model.car_speed > 20.0f * 1609.0f / 3600.0f)
	{
		vector_xyz_safe_normalise_function(&motion_vector, &current_model.car_velocity);
		dot = vector_xyz_dot_product_function(&motion_vector, &current_model.car_attitude.xv);
		abs_dot = (float)fabs(dot);
		if (abs_dot > RAD(10.0f))
		{
			if (dot * SIGN(car_model->steering_position) > RAD(10.0f) && car_model->steering_position * dot > 0.0f)
				car_model->slide = 1;
			car_model->slide_fast = 1;
		}
	}
	state = get_gameflow_race_state();
	if (state == 6)
	{
		if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER || CAR_DATA(car_model)->control_type == 3)
			car_model->super_start_type = 5;
	}
	else if (state == 3)
	{
		float force;
		float offset;

		if (car_model->super_start_type == 5 && car_model->gear > 0)
		{
			float rpm;
			DATABASE_ENGINE *engine = current_model.engine_data;
			CAR_STATE *car;

			offset = car_model->flywheel_rpm - engine->peak_power_rpm;
			rpm = offset / engine->peak_power_rpm;
			index = car_model->physics->index;
			car = CAR_STATE_PTR(index);
			difference = (float)fabs(rpm);
			if (difference <= super_start_perfect_range)
			{
				start_car_model_super_start(car_model, 4);
				if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
					set_hud_super_start_text(car->controller, 0x32f);
			}
			else if (difference <= super_start_good_range)
			{
				start_car_model_super_start(car_model, 1);
				if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
					set_hud_super_start_text(car->controller, 0x330);
			}
			else if (rpm < -super_start_good_range)
			{
				start_car_model_super_start(car_model, 3);
				if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
					set_hud_super_start_text(car->controller, 0x332);
			}
			else
			{
				start_car_model_super_start(car_model, 2);
				if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
					set_hud_super_start_text(car->controller, 0x331);
			}
		}
		if (car_model->super_start_type > 0 && car_model->super_start_type < 5)
		{
			car_model->super_start_timer -= game_delta_time;
			if (car_model->super_start_timer < 0.0f)
			{
				car_model->super_start_type = 0;
				car_model->super_start_strength = 0.0f;
				for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
					car_model->physics->wheels[wheel_loop].wheel->nitro_grip = 0.0f;
			}
			else
			{
				CAR_DATA(car_model)->super_start_strength = car_model->super_start_timer / super_start_perfect_time;
				force = car_model->super_start_strength * car_model->physics->mass;
				force *= car_model->accelerator_position;
				add_dynamic_force(&car_model->physics->centre_of_gravity, &car_model->physics->attitude->zv, force, 7, car_model->physics);
			}
		}
	}
	if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
	{
		float fov;
		ENTITY *camera;
		int player_index;
		int start_type;
		ENTITY *director;

		en = car_model->physics->en;
		player_index = ((DRIVER_ENTITY *)fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR)->data)->player_index;
		director = get_director_entity(get_session_entity(), player_index);
		camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
		start_type = car_model->super_start_type;
		if (start_type == 1)
		{
			if (!super_start_camera_flag[player_index])
			{
				super_start_camera_time[player_index] = 0.0f;
				super_start_camera_flag[player_index] = 1;
			}
			super_start_camera_time[player_index] += get_model_delta_time();
			if (super_start_camera_time[player_index] < 0.25f)
				t_value = MAX(0.0f, MIN(1.0f, super_start_camera_time[player_index] * 4.0f));
			else
				t_value = 1.0f - MAX(0.0f, MIN(1.0f, (super_start_camera_time[player_index] - 0.25f) / 3.75f));
			/* source uncertain (docs/uncertain-matches.md): the pointer in a block of its own, here and in the next branch */
			{
				float *camera_fov = &CAMERA_FOV(camera);

				fov = t_value * 30.0f;
				*camera_fov = fov + 70.0f;
			}
		}
		else if (start_type == 4)
		{
			if (!super_start_camera_flag[player_index])
			{
				super_start_camera_time[player_index] = 0.0f;
				super_start_camera_flag[player_index] = 1;
			}
			super_start_camera_time[player_index] += get_model_delta_time();
			if (super_start_camera_time[player_index] < 0.25f)
				t_value = MAX(0.0f, MIN(1.0f, super_start_camera_time[player_index] * 4.0f));
			else
				t_value = 1.0f - MAX(0.0f, MIN(1.0f, (super_start_camera_time[player_index] - 0.25f) / 4.75f));
			{
				float *camera_fov = &CAMERA_FOV(camera);

				fov = t_value * 50.0f;
				*camera_fov = fov + 70.0f;
			}
		}
		else
		{
			CAMERA_FOV(camera) = 70.0f;
			super_start_camera_flag[player_index] = 0;
		}
	}
	if (car_model->nitro != 0.0f)
	{
		force = super_start_force_scale * car_model->nitro * car_model->physics->mass * car_model->accelerator_position;
		add_dynamic_force(&car_model->physics->centre_of_gravity, &car_model->physics->attitude->zv, force, 7, car_model->physics);
	}
}

// FUNCTION: 0x50d7a0
void model_input_system(CAR_MODEL *car_model, REPLAY_PLAYER *inputs, float *accelerator, float *clutch, signed char *gear, float *brake, float *hand_brake, float *steering)
{
	DATABASE_GEARBOX *gearbox_data;
	DATABASE_ENGINE *engine_data;
	DATABASE_BRAKE *brake_data;
	DATABASE_SETUP *car_setup_data;
	float temp_accelerator_position;
	float temp_brake_position;

	gearbox_data = current_model.gearbox_data;
	engine_data = current_model.engine_data;
	brake_data = current_model.brake_data;
	car_setup_data = current_model.setup_data;
	if (inputs->flags & 0x80)
	{
		(*gear)++;
		if (get_car_model_automatic_gearbox_enabled(car_model) && *gear == 0)
			(*gear)++;
	}
	else if (inputs->flags & 0x100)
	{
		(*gear)--;
		if (get_car_model_automatic_gearbox_enabled(car_model) && *gear == 0)
			(*gear)--;
	}
	*gear = CLAMP(*gear, -1, car_setup_data->number_of_gears - 2);
	if (inputs->flags & 0x40 || car_model->clutch_disabled)
		*clutch = 0.0f;
	else
	{
		float inc = get_model_delta_time() / gearbox_data->clutch_speed;

		if (*accelerator > 0.0f || *brake > 0.0f || (float)fabs(car_model->speed) > 2.5f)
			*clutch += inc;
		else
			*clutch = 0.0f;
		*clutch = CLAMP(*clutch, 0.0f, 1.0f);
	}
	if (inputs->flags & 8)
	{
		car_model->digital_accelerator_position += get_model_delta_time() * engine_data->accelerator_speed;
		car_model->digital_accelerator_position = CLAMP(car_model->digital_accelerator_position, 0.0f, car_model->digital_accelerator_max);
	}
	temp_accelerator_position = MAX(car_model->combined_accelerator_brake_position, car_model->seperate_accelerator_position);
	if (CAR_DATA(car_model)->control_type != 3)
	{
		*accelerator = MAX(temp_accelerator_position, car_model->digital_accelerator_position);
		*accelerator = CLAMP(*accelerator, 0.0f, 1.0f);
		*accelerator = CLAMP(*accelerator, 0.0f, 1.0f);
	}
	if (inputs->flags & 0x10)
	{
		car_model->digital_brake_position += get_model_delta_time() * brake_data->brake_speed;
		car_model->digital_brake_position = CLAMP(car_model->digital_brake_position, 0.0f, car_model->digital_brake_max);
	}
	temp_brake_position = MAX(-car_model->combined_accelerator_brake_position, car_model->seperate_brake_position);
	if (CAR_DATA(car_model)->control_type != 3)
	{
		*brake = MAX(temp_brake_position, car_model->digital_brake_position);
		*brake = CLAMP(*brake, 0.0f, 1.0f);
		*brake = CLAMP(*brake, 0.0f, 1.0f);
	}
	if (inputs->flags & 0x20)
		*hand_brake += get_model_delta_time() * brake_data->brake_speed;
	else
		*hand_brake = 0.0f;
	*hand_brake = CLAMP(*hand_brake, 0.0f, 1.0f);
	if (*brake > 0.0f || *hand_brake > 0.0f)
		CAR_DATA(car_model)->brake_lights_on = 1;
	else
		CAR_DATA(car_model)->brake_lights_on = 0;
	if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER)
	{
		if (inputs->flags & 0x400)
			call_boost_start_function(car_model->physics->en);
		else if (inputs->flags & 0x800)
			call_boost_use_function(car_model->physics->en);
		else
			call_boost_stop_function(car_model->physics->en);
	}
	car_model->accelerator_and_brake_reversed = 0;
	if (get_car_model_automatic_gearbox_enabled(car_model) && (car_model->gear == -1
		|| vector_xyz_dot_product_function(&car_model->physics->state->attitude[0].zv, &car_model->physics->state->velocity[0]) < -2.0))
	{
		float temp = *accelerator;

		*accelerator = *brake;
		*brake = temp;
		car_model->accelerator_and_brake_reversed = 1;
	}
	if (CAR_DATA(car_model)->control_type != 1 && CAR_DATA(car_model)->control_type != 2)
	{
		if (replay->mode != REPLAY_MODE_PLAYING)
		{
			float signed_resolution;
			float accelerator_position;
			float brake_position;
			float steering_position;
			float unsigned_resolution = 255.0f;

			signed_resolution = 127.0f;
			accelerator_position = car_model->accelerator_position;
			accelerator_position *= unsigned_resolution;
			car_model->quantized_accelerator_position = (int)(accelerator_position + 0.5f);
			brake_position = car_model->brake_position;
			brake_position *= unsigned_resolution;
			car_model->quantized_brake_position = (int)(brake_position + 0.5f);
			steering_position = car_model->steering_position;
			steering_position *= signed_resolution;
			car_model->quantized_steering_position = (int)(steering_position + SIGN(car_model->steering_position) * 0.5f);
			set_model_user_unquantized_inputs(car_model, 0);
		}
		else
			set_model_user_unquantized_inputs(car_model, 0);
	}
}

// FUNCTION: 0x50ddd0
void model_ignition_system(float fuel_mass, float *flywheel_rpm, float *accelerator, unsigned char *ignition)
{
	if (*flywheel_rpm <= 100.0f)
	{
		*flywheel_rpm = 0.0f;
		*ignition = 0;
	}
	if (*flywheel_rpm <= 0.0f && fuel_mass > 0.0f)
	{
		*flywheel_rpm = 1000.0f;
		*ignition = 1;
	}
}

// FUNCTION: 0x50de20
void model_aspiration_system(CAR_MODEL *car_model, float flywheel_rpm, float *air_flow, float *turbo_rpm, float *turbo_pressure, float engine_load)
{
	DATABASE_ENGINE *engine = current_model.engine_data;
	float desired_rpm;

	*air_flow = engine->capacity * 0.001f * (flywheel_rpm / 60.0f);
	desired_rpm = car_model->flywheel_rpm / engine->max_rpm;
	switch (engine->aspiration_type)
	{
		case 0:
			break;
		case 1:
			if (car_model->accelerator_position > 0.2f && car_model->clutch_position > 0.5f)
				car_model->delta_turbo_pressure = (car_model->accelerator_position * car_model->accelerator_position * engine->max_turbo_pressure - *turbo_pressure) * 3.0f * get_model_delta_time();
			else
				car_model->delta_turbo_pressure = -*turbo_pressure;
			*turbo_pressure += car_model->delta_turbo_pressure;
			*turbo_pressure = CLAMP(*turbo_pressure, 0.0f, engine->max_turbo_pressure);
			*turbo_rpm += *turbo_pressure * 100000.0f * 8.0f * get_model_delta_time() * engine->one_over_turbo_mass;
			*turbo_rpm = CLAMP(*turbo_rpm, 0.0f, 100000.0f);
			break;
		case 2:
			*turbo_pressure = engine->max_turbo_pressure * desired_rpm;
			break;
		default:
#line 2829 "\fr3\source\model\model.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("MODEL: unknown aspiration type %d", engine->aspiration_type);
			break;
	}
}

// FUNCTION: 0x50dfd0
void model_fueling_system(CAR_MODEL *car_model, float accelerator, float flywheel_rpm, float air_flow, int current_gear, float clutch_position, float *fuel_mass, float *fuel_flow, float *fuel_pipe, float *mixture, VECTOR *position, VECTOR *velocity)
{
	float roughness_modifier;
	DATABASE_ENGINE *engine;
	float result_30;
	float desired_mixture;
	float roughness;
	float result_16;
	float delta_mixture;
	float delta_fuel_flow;
	float desired_fuel_flow;
	CAR_STATE *car;
	float result_6;

	engine = current_model.engine_data;
	if (flywheel_rpm <= engine->tickover_rpm)
	{
		float one_over_tickover_rpm;

		one_over_tickover_rpm = 1.0f / engine->tickover_rpm;
		accelerator = MAX(accelerator, (engine->tickover_rpm - flywheel_rpm) * one_over_tickover_rpm);
	}
	desired_fuel_flow = air_flow * (1.0f / 44100.0f);
	desired_fuel_flow *= accelerator;
	delta_fuel_flow = desired_fuel_flow - *fuel_flow;
	delta_fuel_flow *= 10.0f;
	result_6 = CLAMP(delta_fuel_flow, -engine->max_delta_fuelflow, engine->max_delta_fuelflow);
	delta_fuel_flow = result_6;
	*fuel_flow += delta_fuel_flow * get_model_delta_time();
	if (flywheel_rpm > engine->max_rpm * 0.97f && (float)sin(car_model->flywheel_angle) < 0.85f)
		*fuel_flow *= engine->fuel_cutoff;
	if (air_flow > 0.0f)
		desired_mixture = *fuel_flow / air_flow * 44100.0f;
	else
		desired_mixture = 0.0f;
	delta_mixture = (desired_mixture - *mixture) * 50.0f;
	*mixture += delta_mixture * get_model_delta_time();
	if (engine->roughness > 0.0f && car_model->gear != -1)
	{
		float factor;
		float inner;

		car_model->flywheel_angle += car_model->flywheel_rpm * TWO_PI / 60.0f;
		roughness = (float)sin(car_model->flywheel_angle * 0.001f) * engine->roughness;
		roughness_modifier = 1.0f - car_model->flywheel_rpm / engine->max_rpm;
		if (roughness_modifier < 0.0f)
			result_16 = 0.0f;
		else
		{
			if (roughness_modifier > 1.0f)
				inner = 1.0f;
			else
				inner = roughness_modifier;
			result_16 = inner;
		}
		roughness *= result_16;
		factor = 1.0f - car_model->accelerator_position;
		roughness *= factor;
		*mixture -= roughness;
	}
	car = CAR_STATE_PTR(current_model.car_player_index);
	if (flywheel_rpm > engine->max_rpm * 0.75f && car_model->engine_load < 0.25f)
		car->backfire = 1;
	else
		car->backfire = 0;
	if (*mixture < 0.0f)
		result_30 = 0.0f;
	else
	{
		float limited_30;

		limited_30 = *mixture > 1.0f ? 1.0f : *mixture;
		result_30 = limited_30;
	}
	*mixture = result_30;
}

// FUNCTION: 0x50e280
void model_engine_system(CAR_MODEL *car_model, DATABASE_ENGINE *engine, float mixture, float clutch_resistance, float *flywheel_power, float *flywheel_rpm)
{
	float instant_torque;
	float engine_resistance;
	float gear_resistance;
	DATABASE_SETUP *car_setup = CAR_DATABASE(car_model)->setup;

	{
		float rpm = CLAMP(*flywheel_rpm, -20000.0f, 20000.0f);

		*flywheel_rpm = rpm;
	}
	*flywheel_power = get_model_engine_power(engine, *flywheel_rpm);
	if ((unsigned char)get_driver_profile_multiplayer_catchup_flag(get_current_driver_profile_index()))
		*flywheel_power *= car_model->multiplayer_catchup + 1.0f;
	*flywheel_power *= car_model->performance_tuning_values[2];
	switch (engine->aspiration_type)
	{
		case 0:
			break;
		case 1:
		case 2:
			*flywheel_power *= car_model->turbo_pressure * 0.1f * engine->number_of_turbos + 1.0f;
			break;
	}
	instant_torque = *flywheel_power;
	if (instant_torque > 0.0f)
		instant_torque *= mixture;
	engine_resistance = (*flywheel_rpm - engine->tickover_rpm) / engine->tickover_rpm * 60.0f;
	gear_resistance = ((car_setup->number_of_gears - 2 - (float)fabs(car_model->gear)) * 0.1f + 1.4f);
	engine_resistance *= gear_resistance;
	engine_resistance = (1.0f - car_model->accelerator_position) * engine_resistance * engine->engine_braking;
	instant_torque = instant_torque - clutch_resistance * 0.1f - MAX(engine_resistance, 0.0f);
	if ((float)fabs(car_model->speed) < 2.5f)
		instant_torque = MAX(0.0f, instant_torque);
	*flywheel_power = instant_torque;
	car_model->last_flywheel_rpm = *flywheel_rpm;
}

// FUNCTION: 0x50e450
void model_clutch_system(CAR_MODEL *car_model, float clutch, float *flywheel_power, float *flywheel_rpm, float gearbox_resistance, float *clutch_power, float *clutch_rpm, float *clutch_resistance)
{
	float delta_time;
	float clutch_position;
	float rpm_difference;
	float limited_position;
	float engaged_clutch_power;
	float desired_rpm_force;
	float force;
	float disengaged_rpm;
	DATABASE_GEARBOX *gearbox;
	float disengaged_clutch_resistance;
	float target_rpm;
	float clutch_fade_value;
	float new_flywheel_rpm;
	float limited_resistance;
	float limited_fade_value;
	float position;
	float engaged_rpm;
	float desired_rpm;
	float gearbox_rpm;
	float new_clutch_resistance;
	DATABASE_ENGINE *engine = current_model.engine_data;
	float engaged_clutch_resistance;
	float rpm_range;

	gearbox = current_model.gearbox_data;
	disengaged_clutch_resistance = car_model->clutch_rpm * 0.01f;
	target_rpm = car_model->mixture * engine->max_rpm;
	if (car_model->gear == 0 || car_model->clutch_disabled)
		target_rpm = target_rpm * 2.0f;
	disengaged_rpm = MAX(target_rpm, 0.0f);
	engaged_clutch_power = MIN(*flywheel_power, gearbox->clutch_max_power);
	if (gearbox_resistance < gearbox->clutch_max_power)
		limited_resistance = gearbox_resistance;
	else
		limited_resistance = gearbox->clutch_max_power;
	engaged_clutch_resistance = limited_resistance;
	gearbox_rpm = car_model->gearbox_rpm;
	engaged_rpm = gearbox_rpm * car_model->gearbox_current_gearing;
	if (car_model->gear == 0 || car_model->clutch_disabled)
		engaged_rpm = disengaged_rpm;
	if (!car_model->clutch_disabled && car_model->ignition && (car_model->gear == 1 || car_model->gear == -1) && engaged_rpm < engine->peak_power_rpm && disengaged_rpm > engine->peak_power_rpm)
	{
		car_model->clutch_position = (engine->peak_power_rpm - disengaged_rpm) / (engaged_rpm - disengaged_rpm);
		car_model->clutch_position = MAX(0.25f, car_model->clutch_position);
	}
	if (car_model->clutch_position < 0.0f)
		clutch_position = 0.0f;
	else
	{
		/* source uncertain (docs/uncertain-matches.md): position is set from limited_position in both branches */
		if (car_model->clutch_position > 1.0f)
		{
			limited_position = 1.0f;
			position = limited_position;
		}
		else
		{
			limited_position = car_model->clutch_position;
			position = limited_position;
		}
		clutch_position = position;
	}
	car_model->clutch_position = clutch_position;
	if (car_model->clutch_disabled)
	{
		rpm_difference = disengaged_rpm - *flywheel_rpm;
		desired_rpm_force = rpm_difference * 2.0f;
	}
	else
	{
		float max_force = 6000.0f;

		rpm_range = engaged_rpm - disengaged_rpm;
		desired_rpm = rpm_range * car_model->clutch_position + disengaged_rpm;
		force = (desired_rpm - *flywheel_rpm) * (car_model->clutch_position * 1.0f + 1.0f);
		force *= 10.0f;
		desired_rpm_force = CLAMP(force, -max_force, max_force);
	}
	desired_rpm_force /= engine->flywheel_mass * engine->flywheel_radius;
	delta_time = get_model_delta_time();
	*flywheel_rpm += desired_rpm_force * delta_time;
	if (*flywheel_rpm < 0.0f)
		new_flywheel_rpm = 0.0f;
	else
		new_flywheel_rpm = *flywheel_rpm > 20000.0f ? 20000.0f : *flywheel_rpm;
	*flywheel_rpm = new_flywheel_rpm;
	clutch_fade_value = car_model->clutch_position * 4.0f;
	if (clutch_fade_value < 1.0f)
		limited_fade_value = clutch_fade_value;
	else
		limited_fade_value = 1.0f;
	clutch_fade_value = limited_fade_value;
	*clutch_power = clutch_fade_value * engaged_clutch_power;
	*clutch_resistance = (engaged_clutch_resistance - disengaged_clutch_resistance) * car_model->clutch_position + disengaged_clutch_resistance;
	if (*clutch_resistance > 0.0f)
		new_clutch_resistance = *clutch_resistance;
	else
		new_clutch_resistance = 0.0f;
	*clutch_resistance = new_clutch_resistance;
}

// FUNCTION: 0x50e780
void model_gearbox_system(CAR_MODEL *car_model, float *clutch_power, float *clutch_rpm, int gear, float brake_resistance, float wheel_resistance, float *gearbox_power, float *gearbox_rpm, float *gearbox_resistance)
{
	int traction_type;
	float this_rpm;
	float disengaged_gearbox_resistance;
	float disengaged_clutch_rpm;
	float fade_value;
	float disengaged_gearbox_power;
	float disengaged_gearing;
	int input;
	float delay_timer;
	float engaged_gearbox_resistance;
	float resistance;
	CAR_STATE *car = CAR_STATE_PTR(current_model.car_player_index);
	float engaged_gearbox_power;
	float engaged_clutch_rpm;
	DATABASE_SETUP *car_setup;
	float engaged_gearing;
	DATABASE_ENGINE *engine = current_model.engine_data;
	DATABASE_GEARBOX *gearbox;
	float result_20;
	float result_2;

	gearbox = current_model.gearbox_data;
	result_2 = SIGN(car_model->gearbox_rpm);
	resistance = result_2 * 0.01f;
	car_setup = current_model.setup_data;
	car_model->gear_change_timer += get_model_delta_time();
	get_car_entity_powered_tyre_data(car_model->physics->en);
	if (gear)
	{
		engaged_gearing = car_setup->gearing[gear + 1] * car_setup->gearing[1];
		engaged_gearbox_power = (*clutch_power - resistance) * car_model->gearbox_current_gearing;
		engaged_gearbox_resistance = (float)fabs(resistance + brake_resistance + (float)fabs(wheel_resistance));
		engaged_clutch_rpm = *gearbox_rpm * car_model->gearbox_current_gearing;
	}
	else
	{
		engaged_gearing = car_setup->gearing[gear + 1] * car_setup->gearing[1];
		engaged_gearbox_power = 0.0f;
		engaged_gearbox_resistance = (float)fabs(resistance);
		engaged_clutch_rpm = *clutch_rpm + *clutch_power / (engine->flywheel_mass * engine->flywheel_radius) * 60.0f * get_model_delta_time();
	}
	disengaged_gearing = car_setup->gearing[1];
	disengaged_gearbox_power = -resistance;
	disengaged_gearbox_resistance = (float)fabs(*clutch_rpm * resistance);
	disengaged_clutch_rpm = *clutch_rpm + *clutch_power / (engine->flywheel_mass * engine->flywheel_radius) * 60.0f * get_model_delta_time();
	fade_value = car_model->clutch_position;
	*gearbox_resistance = (float)fabs((engaged_gearbox_resistance - disengaged_gearbox_resistance) * fade_value + disengaged_gearbox_resistance);
	*clutch_rpm = (engaged_clutch_rpm - disengaged_clutch_rpm) * fade_value + disengaged_clutch_rpm;
	if (car_model->clutch_position > 0.0f)
		fade_value = 1.0f;
	*gearbox_power = (engaged_gearbox_power - disengaged_gearbox_power) * fade_value + disengaged_gearbox_power;
	car_model->gearbox_current_gearing = (engaged_gearing - disengaged_gearing) * fade_value + disengaged_gearing;
	car_model->gearbox_current_gearing /= car_model->nitro * 0.2f + 1.0f;
	result_20 = MAX(*clutch_rpm, 0.0f);
	*clutch_rpm = result_20;
	if (!(replay->mode != REPLAY_MODE_PLAYING || ((CAR_ENTITY *)current_model.car_en->data)->control_type == 1 || ((CAR_ENTITY *)current_model.car_en->data)->control_type == 2))
		return;
	if ((car_model->clutch_position == 0.0f || car_model->inputs & 0x40) && car_model->gear_change_timer >= gearbox->clutch_speed)
		model_clutch_off(car_model, 0);
	if (*(unsigned short *)&car_model->inputs & 0x380)
	{
		*(unsigned short *)&car_model->inputs = *(unsigned short *)&car_model->inputs & ~0x180;
		return;
	}
	if (car_model->clutch_disabled)
		return;
	this_rpm = (float)fabs(car_model->gearbox_rpm) * car_model->gearbox_current_gearing;
	if (((CAR_ENTITY *)current_model.car_en->data)->control_type == 3)
		input = 1;
	else
		input = car_model_automatic_gearbox(car_model, car_model->inputs, this_rpm, car_model->gear);
	traction_type = check_powered_wheels_have_traction(car_model);
	if (input & 0x80)
	{
		if (car_model->clutch_position < 1.0f)
			input = 1;
		delay_timer = gearbox->clutch_speed * 2.0f;
		if (car_model->gear != 0 && traction_type != 3)
			input = 1;
	}
	else
	{
		delay_timer = gearbox->clutch_speed * 2.0f;
		if (traction_type == 2)
			input = 1;
	}
	if (!get_car_model_automatic_gearbox_enabled(car_model))
		return;
	if (car_model->gear_change_timer > delay_timer || car_model->gear == -1)
	{
		if ((float)fabs(car->speed) < 2.0f)
		{
			if (car_model->gear != -1)
			{
				if (car_model->brake_position > 0.1f)
				{
					input &= ~0x180;
					input |= 0x100;
				}
			}
			else if (car_model->brake_position > 0.1f)
				input |= 0x80;
			if (car_model->clutch_position < 1.0f)
				input = 1;
		}
		car_model->inputs |= input;
		if (input != 1)
		{
			car->gear_changed = 1;
			model_clutch_on(car_model, 0);
			car_model->gear_change_timer = 0.0f;
		}
	}
}

// FUNCTION: 0x50ebb0
void model_suspension_system(CAR_MODEL *car_model, float steering, float *wheel_heading)
{
	float side_lower;
	VECTOR wheel_position;
	float rest_length;
	DATABASE_SETUP *car_setup;
	float dot;
	float lower_tie_length;
	float sign;
	VECTOR camber_vector;
	float camber_result;
	float upper_tie_length;
	VECTOR world_camber_vector;
	float outer_tie_spacing;
	VECTOR inner_upper_tie_position;
	float inner_tie_spacing;
	float scale;
	VECTOR outer_lower_tie_position;
	VECTOR cross;
	float camber_sign;
	float time_scale;
	int wheel_loop;
	float value;
	VECTOR lower_tie_vector;
	VECTOR normal;
	float *camber_thrust;
	int axle_type;
	float y;

	car_setup = current_model.setup_data;
	time_scale = get_model_delta_time() / rigid_body_delta_time;
	for (wheel_loop = 0; wheel_loop <= 3; wheel_loop++)
	{
		VECTOR upper_tie_vector;
		float camber_angle;
		VECTOR inner_lower_tie_position;
		float thrust;
		float side_upper;
		VECTOR outer_upper_tie_position;
		float camber_limited;
		DATABASE_TYRE *tyre;

		axle_type = AXLE(wheel_loop);
		tyre = current_model.tyre_data[axle_type];
		VECTOR_COPY(wheel_position, car_model->physics->wheels[wheel_loop].position[0]);
		wheel_position.x = car_model->physics->wheels[wheel_loop].wheel->position.x;
		inner_tie_spacing = SETUP(car_setup->suspension_inner_tie_spacing, axle_type);
		outer_tie_spacing = SETUP(car_setup->suspension_outer_tie_spacing, axle_type);
		upper_tie_length = SETUP(car_setup->suspension_upper_tie_length, axle_type);
		lower_tie_length = SETUP(car_setup->suspension_lower_tie_length, axle_type);
		VECTOR_COPY(inner_upper_tie_position, car_model->physics->wheels[wheel_loop].wheel->position);
		/* source uncertain (docs/uncertain-matches.md): the order of these lines, and the SIGN and CLAMP below written with if and named results */
		inner_lower_tie_position.x = car_model->physics->wheels[wheel_loop].wheel->position.x;
		inner_upper_tie_position.y += -0.3f + inner_tie_spacing * 0.5f;
		inner_lower_tie_position.y = car_model->physics->wheels[wheel_loop].wheel->position.y;
		inner_lower_tie_position.z = car_model->physics->wheels[wheel_loop].wheel->position.z;
		inner_lower_tie_position.w = car_model->physics->wheels[wheel_loop].wheel->position.w;
		inner_lower_tie_position.y += -0.3f - inner_tie_spacing * 0.5f;
		VECTOR_COPY(outer_upper_tie_position, wheel_position);
		rest_length = (upper_tie_length + lower_tie_length) * 0.5f;
		if (car_model->physics->wheels[wheel_loop].wheel->position.x >= 0.0f)
			side_upper = 1.0f;
		else
			side_upper = -1.0f;
		outer_upper_tie_position.x += side_upper * rest_length;
		VECTOR_COPY(outer_lower_tie_position, wheel_position);
		outer_upper_tie_position.y += tyre->radius + outer_tie_spacing * 0.5f;
		if (car_model->physics->wheels[wheel_loop].wheel->position.x >= 0.0f)
			side_lower = 1.0f;
		else
			side_lower = -1.0f;
		outer_lower_tie_position.x += side_lower * rest_length;
		outer_lower_tie_position.y += tyre->radius - outer_tie_spacing * 0.5f;
		VECTOR_SUBTRACT(upper_tie_vector, outer_upper_tie_position, inner_upper_tie_position);
		VECTOR_SUBTRACT(lower_tie_vector, outer_lower_tie_position, inner_lower_tie_position);
		vector_xyz_safe_normalise_function(&upper_tie_vector, &upper_tie_vector);
		vector_xyz_safe_normalise_function(&lower_tie_vector, &lower_tie_vector);
		VECTOR_SCALE(upper_tie_vector, upper_tie_length);
		VECTOR_SCALE(lower_tie_vector, lower_tie_length);
		VECTOR_ADD(camber_vector, upper_tie_vector, inner_upper_tie_position);
		VECTOR_SUBTRACT(camber_vector, camber_vector, inner_lower_tie_position);
		VECTOR_SUBTRACT(camber_vector, camber_vector, lower_tie_vector);
		vector_xyz_safe_normalise_function(&camber_vector, &camber_vector);
		VECTOR_COPY(normal, car_model->physics->wheels[wheel_loop].previous_normal);
		dot = vector_xyz_dot_product_function(&normal, &current_model.car_attitude.zv);
		scale = -dot;
		VECTOR_ADD_SCALED(normal, current_model.car_attitude.zv, scale);
		vector_xyz_safe_normalise_function(&normal, &normal);
		multiply_3d_matrix_vector(&world_camber_vector, &current_model.car_attitude, &camber_vector);
		if (vector_xyz_dot_product_function(&world_camber_vector, &current_model.car_attitude.xv) >= 0.0f)
			camber_sign = 1.0f;
		else
			camber_sign = -1.0f;
		sign = camber_sign;
		if (camber_vector.y < -1.0f)
			camber_result = -1.0f;
		else
		{
			if (camber_vector.y > 1.0f)
				camber_limited = 1.0f;
			else
				camber_limited = camber_vector.y;
			camber_result = camber_limited;
		}
		y = camber_result;
		car_model->physics->wheels[wheel_loop].wheel->camber = (float)acos(y) * -sign;
		dot = vector_xyz_dot_product_function(&world_camber_vector, &normal);
		dot = CLAMP(dot, -1.0f, 1.0f);
		camber_angle = (float)acos(dot);
		vector_xyz_cross_product_function(&cross, &normal, &current_model.car_attitude.zv);
		sign = SIGN(vector_xyz_dot_product_function(&world_camber_vector, &cross));
		car_model->physics->wheels[wheel_loop].wheel->world_camber_sign = sign * dot;
		car_model->physics->wheels[wheel_loop].wheel->world_camber = sign * camber_angle;
		camber_thrust = get_tyre_camber_thrust(tyre);
		value = (float)fabs(car_model->physics->wheels[wheel_loop].wheel->world_camber * (180.0f / PI)) * 0.1f;
		thrust = get_interpolated_graph_value(camber_thrust, value, 9) * sign;
		thrust *= car_model->physics->wheels[wheel_loop].wheel->load * 0.02f;
		if (car_model->physics->wheels[wheel_loop].contact)
		{
			thrust *= time_scale;
			thrust *= get_model_delta_time() / rigid_body_delta_time;
			add_dynamic_force(&car_model->physics->wheels[wheel_loop].offset, &car_model->physics->wheels[wheel_loop].wheel->axle, thrust, 13, car_model->physics);
		}
	}
	*wheel_heading = steering;
}

// FUNCTION: 0x50f370
void model_anti_roll_and_dive_system(CAR_MODEL *car_model)
{
	float scale;
	int wheel_loop;
	DATABASE_SETUP *car_setup;

	car_setup = current_model.setup_data;
	scale = get_model_delta_time() / rigid_body_delta_time;
	for (wheel_loop = 0; wheel_loop < 3; wheel_loop += 2)
	{
		float force;
		float other_force;
		float difference;
		int axle;
		int other_wheel;

		axle = AXLE(wheel_loop);
		other_wheel = wheel_loop + 1;
		difference = car_model->physics->wheels[wheel_loop].wheel->compression[0] - car_model->physics->wheels[other_wheel].wheel->compression[0];
		difference *= 0.5f;
		difference *= SETUP(car_setup->anti_rollbar_stiffness, axle) * 0.001f;
		other_force = -difference;
		force = difference * scale;
		add_dynamic_force(&car_model->physics->wheels[wheel_loop].wheel->contact_position, &car_model->physics->attitude->yv, force, 16, car_model->physics);
		other_force *= scale;
		add_dynamic_force(&car_model->physics->wheels[other_wheel].wheel->contact_position, &car_model->physics->attitude->yv, other_force, 16, car_model->physics);
	}
	for (wheel_loop = 0; wheel_loop <= 1; wheel_loop++)
	{
		float force;
		float other_force;
		float difference;
		int axle;
		int other_wheel;

		axle = AXLE(wheel_loop);
		other_wheel = wheel_loop + 2;
		difference = car_model->physics->wheels[wheel_loop].wheel->compression[0] - car_model->physics->wheels[other_wheel].wheel->compression[0];
		difference *= 0.5f;
		difference *= SETUP(car_setup->anti_dive_stiffness, axle) * 0.001f;
		other_force = -difference;
		force = difference * scale;
		add_dynamic_force(&car_model->physics->wheels[wheel_loop].wheel->contact_position, &car_model->physics->attitude->yv, force, 15, car_model->physics);
		other_force *= scale;
		add_dynamic_force(&car_model->physics->wheels[other_wheel].wheel->contact_position, &car_model->physics->attitude->yv, other_force, 15, car_model->physics);
	}
}

// FUNCTION: 0x50f590
void model_steering_input_system(CAR_MODEL *car_model, float steering, float *wheel_heading)
{
	float steering_max;
	float wheel_input;
	VECTOR motion_vector;
	float *wheel_input_array;
	float interpolant;
	int player_id;
	int controller_type;
	DATABASE_CONTROL *control;
	float steering_input;
	float t_value;

	control = current_model.control_data;
	steering_max = 0.0f;
	player_id = current_model.driver_player_index;
	if (((CAR_ENTITY *)current_model.car_en->data)->control_type == CONTROL_TYPE_PLAYER)
		controller_type = get_car_controller_type(current_model.car_en);
	else
		controller_type = 1;
	switch (controller_type)
	{
		case 1:
		case 2:
		{
			float steering_speed;
			float delta_heading;
			double steering_magnitude;
			float heading;
			float new_steering_max;
			float slide_heading;
			float pitch;

			if (((CAR_ENTITY *)current_model.car_en->data)->control_type == 1)
				steering_max = get_model_max_steering_angle(control, 0.0f);
			else
				steering_max = get_model_max_steering_angle(control, current_model.car_speed);
			steering_input = steering_max * steering;
			steering_speed = get_model_max_steering_speed(control, current_model.car_speed);
			if (car_model->slide)
			{
				float temp_steering;

				multiply_3d_transpose_matrix_vector(&motion_vector, &current_model.car_attitude, &current_model.car_velocity);
				vector_xyz_safe_normalise_function(&motion_vector, &motion_vector);
				get_vector_heading_and_pitch(&motion_vector, &slide_heading, &pitch);
				t_value = (float)fabs(car_model->physics->state->angular_velocity[0].y) / model_slide_velocity_range;
				heading = (float)fabs(slide_heading) / model_slide_heading_range;
				heading *= heading;
				temp_steering = t_value + heading;
				steering_magnitude = fabs(steering);
				new_steering_max = (float)(((model_slide_steering_maximum - model_slide_steering_minimum) * (temp_steering * 0.5f) + model_slide_steering_minimum) * steering_magnitude) * slide_heading;
				t_value = (float)fabs(car_model->physics->state->angular_velocity[0].y) / model_slide_steering_fade_velocity;
				t_value = CLAMP(t_value, 0.0f, 1.0f);
				temp_steering = (1.0f - t_value) * model_slide_steering_input_scale * steering_input;
				if (steering > 0.0f)
					steering_input = MAX(temp_steering, new_steering_max);
				else
					steering_input = MIN(temp_steering, new_steering_max);
				if (!(*wheel_heading * new_steering_max > 0.0f && (float)fabs(*wheel_heading) > (float)fabs(new_steering_max)))
					steering_speed *= control->steering_return_speed;
			}
			else if (car_model->slide_fast)
				steering_speed *= control->steering_return_speed;
			else if (steering_input * *wheel_heading < 0.0f)
				steering_speed *= control->steering_return_speed;
			else if ((float)fabs(steering_input) < (float)fabs(*wheel_heading))
				steering_speed *= control->steering_return_speed;
			if (((CAR_ENTITY *)current_model.car_en->data)->control_type == 1)
				steering_speed *= 10.0f;
			move_steering_towards(car_model, steering_input, wheel_heading, &delta_heading, get_model_delta_time(), current_model.car_speed, steering_speed);
			break;
		}
		case 3:
		{
			float array_position;
			float end_value;
			int end;
			float start_value;
			float linearity;
			int start;

			steering_max = get_model_max_wheel_angle(control, current_model.car_speed);
			wheel_input_array = get_database_control_wheel_input_array(control);
			linearity = get_driver_profile_steering_wheel_linearity(player_id) + 0.5f;
			array_position = (float)fabs(steering) * 10.0f;
			start = (int)array_position;
			end = (int)(array_position + 1.0f);
			start = CLAMP(start, 0, 9);
			end = CLAMP(end, 1, 10);
			interpolant = array_position - start;
			interpolant = CLAMP(interpolant, 0.0f, 1.0f);
			start = CLAMP(start, 0, 8);
			end = CLAMP(end, 0, 9);
			start_value = wheel_input_array[start];
			end_value = wheel_input_array[end];
			start_value = (float)pow(start_value, linearity);
			end_value = (float)pow(end_value, linearity);
			wheel_input = (end_value - start_value) * interpolant + start_value;
			wheel_input *= SIGN(steering);
			*wheel_heading = steering_max * wheel_input;
			break;
		}
		default:
#line 4075 "\fr3\source\model\model.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown controller type %d", controller_type);
			break;
	}
	*wheel_heading = CLAMP(*wheel_heading, -2.0f * steering_max, 2.0f * steering_max);
}

// FUNCTION: 0x50fae0
void model_steering_system(CAR_MODEL *car_model, float steering, float *wheel_heading)
{
	float car_wheel_heading[NUM_WHEELS];
	VECTOR friction_vector;
	DATABASE_SETUP *car_setup;
	float turn_radius;
	int axle_type;
	float wheel_sign;
	float half_track_width;
	float heading;
	float result_8;
	int loop;

	car_setup = current_model.setup_data;
	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		axle_type = AXLE(loop);
		wheel_sign = SIGN((float)(loop % 2 - 1));
		car_wheel_heading[loop] = RAD(SETUP(car_setup->wheel_toe_in, axle_type)) * wheel_sign;
		car_model->physics->wheels[loop].wheel->heading = 0.0f;
	}
	if (*wheel_heading != 0.0f)
	{
		float half_wheel_base;

		half_wheel_base = (car_model->physics->wheels[0].position[0].z - car_model->physics->wheels[2].position[0].z) * 0.5f;
		half_track_width = (car_model->physics->wheels[1].position[0].x - car_model->physics->wheels[0].position[0].x) * 0.5f;
		result_8 = CLAMP(*wheel_heading, -PI / 2.0f, PI / 2.0f);
		*wheel_heading = result_8;
		turn_radius = half_wheel_base * 2.0f / (float)tan(*wheel_heading);
		car_wheel_heading[0] += (float)atan2(half_wheel_base * 2.0f, turn_radius + half_track_width);
		car_wheel_heading[1] += (float)atan2(half_wheel_base * 2.0f, turn_radius - half_track_width);
		if (turn_radius < 0.0f)
		{
			car_wheel_heading[0] -= PI;
			car_wheel_heading[1] -= PI;
		}
		car_model->physics->wheels[0].wheel->heading = car_wheel_heading[0];
		car_model->physics->wheels[1].wheel->heading = car_wheel_heading[1];
		get_vector_from_heading(&friction_vector, car_wheel_heading[0]);
		car_model->physics->wheels[0].wheel->rolling_direction.x = friction_vector.x;
		car_model->physics->wheels[0].wheel->rolling_direction.y = friction_vector.y;
		car_model->physics->wheels[0].wheel->rolling_direction.z = friction_vector.z;
		car_model->physics->wheels[0].wheel->rolling_direction.w = friction_vector.w;
		get_vector_from_heading(&friction_vector, car_wheel_heading[1]);
		car_model->physics->wheels[1].wheel->rolling_direction.x = friction_vector.x;
		car_model->physics->wheels[1].wheel->rolling_direction.y = friction_vector.y;
		car_model->physics->wheels[1].wheel->rolling_direction.z = friction_vector.z;
		car_model->physics->wheels[1].wheel->rolling_direction.w = friction_vector.w;
	}
}

// FUNCTION: 0x50fdb0
void model_limited_slip_differential(CAR_MODEL *car_model, float *gearbox_power, float *wheel_torque)
{
	int loop;
	DATABASE_GEARBOX *gearbox;
	float part_13;
	float part_20;
	float shift;
	float wheel_power_percentage[NUM_WHEELS];
	float one_over_number_of_driven_wheels;
	float sign;
	float diff;

	gearbox = current_model.gearbox_data;
	wheel_power_percentage[0] = 0.0f;
	wheel_power_percentage[1] = 0.0f;
	wheel_power_percentage[2] = 0.0f;
	wheel_power_percentage[3] = 0.0f;
	one_over_number_of_driven_wheels = gearbox->drive_type == 3 ? 0.25f : 0.5f;
	if (gearbox->drive_type == 1 || gearbox->drive_type == 3)
	{
		float diff;

		sign = SIGN(*gearbox_power);
		switch (gearbox->diff_type)
		{
			case 1:
				wheel_power_percentage[1] = wheel_power_percentage[0] = 1.0f;
				break;
			case 2:
				diff = car_model->physics->wheels[0].wheel->rpm - car_model->physics->wheels[1].wheel->rpm;
				diff *= 0.005f;
				shift = CLAMP(diff, -1.0f, 1.0f);
				diff = shift;
				shift = model_differential_power_shift * sign * diff;
				wheel_power_percentage[0] = 1.0f - shift;
				wheel_power_percentage[1] = 1.0f + shift;
				break;
			case 3:
				shift = gearbox->torque_shift * car_model->steering_position;
				wheel_power_percentage[0] = 1.0f + shift;
				wheel_power_percentage[1] = 1.0f - shift;
				break;
			default:
#line 4246 "\fr3\source\model\model.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("MODEL: unknown diff type %d", gearbox->diff_type);
				break;
		}
	}
	if (gearbox->drive_type == 2 || gearbox->drive_type == 3)
	{
		float sign;

		sign = SIGN(*gearbox_power);
		diff = car_model->physics->wheels[2].wheel->rpm - car_model->physics->wheels[3].wheel->rpm;
		diff *= 0.005;
		if (car_model->nitro > 0.0f)
			diff = CLAMP(diff, -0.1f, 0.1f);
		else
		{
			float result_21;

			if (diff < -1.0f)
				result_21 = -1.0f;
			else
			{
				float limited_21;

				limited_21 = diff > 1.0f ? 1.0f : diff;
				result_21 = limited_21;
			}
			diff = result_21;
			result_21 = diff;
			result_21 = diff;
		}
		switch (gearbox->diff_type)
		{
			case 1:
				wheel_power_percentage[3] = wheel_power_percentage[2] = 1.0f;
				break;
			case 2:
				part_13 = model_differential_preload_shift * sign;
				shift = part_13 * diff;
				wheel_power_percentage[2] = 1.0f - shift;
				wheel_power_percentage[3] = 1.0f + shift;
				break;
			case 3:
			default:
#line 4302 "\fr3\source\model\model.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("MODEL: unknown diff type %d", gearbox->diff_type);
				break;
		}
	}
	for (loop = 0; loop < NUM_WHEELS; loop++)
		wheel_torque[loop] = one_over_number_of_driven_wheels * *gearbox_power * wheel_power_percentage[loop];
	if (gearbox->drive_type == 3)
	{
		wheel_torque[0] *= gearbox->drive_split * 2.0f;
		wheel_torque[1] *= gearbox->drive_split * 2.0f;
		wheel_torque[2] *= 1.0f - (gearbox->drive_split * 2.0f - 1.0f);
		part_20 = gearbox->drive_split * 2.0f - 1.0f;
		wheel_torque[3] *= 1.0f - part_20;
	}
}

// FUNCTION: 0x510140
void model_brake_system(CAR_MODEL *car_model, float brake, float hand_brake, float *braking_force, float *brake_resistance)
{
	float impulse;
	float distribution;
	DATABASE_TYRE *tyre;
	DATABASE_BRAKE *brakes;
	DATABASE_SETUP *car_setup;
	int loop;

	if (brake == 0.0f && hand_brake == 0.0f)
	{
		braking_force[0] = 0.0f;
		braking_force[1] = 0.0f;
		braking_force[2] = 0.0f;
		braking_force[3] = 0.0f;
	}
	car_setup = current_model.setup_data;
	brakes = current_model.brake_data;
	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		float disc_velocity;
		float fmax;
		int axle_index;
		int axle;
		float sign;
		float force;

		braking_force[loop] = 0.0f;
		axle = (loop >= 2 ? 2 : 1);
		axle_index = axle;
		if (axle == 2)
			distribution = 1.0f - car_setup->brake_distribution;
		else
			distribution = car_setup->brake_distribution;
		tyre = current_model.tyre_data[axle_index];
		disc_velocity = car_model->physics->wheels[loop].wheel->rpm / 60.0f * (brakes->brake_radius[axle_index] * TWO_PI);
		impulse = car_model->wheel_torque[loop] * tyre->one_over_radius + car_model->physics->wheels[loop].wheel->ground_force;
		if (!tyre)
			sign = 0.0f;
		impulse = disc_velocity * tyre->mass * one_over_rigid_body_delta_time + impulse;
		impulse = (float)fabs(impulse);
		fmax = brakes->brake_max_force[axle_index];
		fmax = fmax * distribution * 2.0f;
		sign = SIGN(disc_velocity);
		fmax *= sign;
		force = CLAMP(fmax, -impulse, impulse);
		fmax = force;
		if (loop == 0 || loop == 1)
			braking_force[loop] = fmax * brake;
		else if (hand_brake > 0.0f)
			braking_force[loop] = hand_brake * SIGN(disc_velocity) * 0.5f * impulse;
		else
			braking_force[loop] = fmax * brake;
		if (hand_brake == 0.0f)
		{
			if (loop == 0)
				braking_force[loop] *= 1.0f - car_model->steering_position * 0.85f;
			else if (loop == 1)
				braking_force[loop] *= 1.0f + car_model->steering_position * 0.85f;
			else if (loop == 2)
			{
				float percentage_shift;

				percentage_shift = 0.0f;
				percentage_shift *= car_model->steering_position;
				braking_force[loop] *= 1.0f - percentage_shift;
			}
			else if (loop == 3)
			{
				float percentage_shift;

				percentage_shift = 0.0f;
				percentage_shift *= car_model->steering_position;
				braking_force[loop] *= 1.0f + percentage_shift;
			}
		}
		if (car_model->physics->wheels[loop].contact)
		{
			VECTOR motion_vector;

			motion_vector.x = car_model->physics->state->velocity[0].x;
			motion_vector.y = car_model->physics->state->velocity[0].y;
			motion_vector.z = car_model->physics->state->velocity[0].z;
			motion_vector.w = car_model->physics->state->velocity[0].w;
			vector_xyz_safe_normalise_function(&motion_vector, &motion_vector);
			add_dynamic_force(&car_model->physics->centre_of_gravity, &motion_vector, -brakes->additional_braking * brake, 11, car_model->physics);
		}
	}
}

// FUNCTION: 0x510440
void model_tyre_contact_patch(CAR_MODEL *car_model)
{
	int wheel_loop;

	for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
	{
		DATABASE_TYRE *tyre_data = current_model.tyre_data[AXLE(wheel_loop)];
		float sign_x_positional_movement = SIGN(car_model->physics->wheels[wheel_loop].wheel->position.x);
		float x_positional_movement = sign_x_positional_movement * 0.5f * tyre_data->width * 0.8f;
		float x = car_model->physics->wheels[wheel_loop].wheel->position.x;

		car_model->physics->wheels[wheel_loop].position[0].x = x + x_positional_movement;
	}
}

/* source uncertain (docs/uncertain-matches.md): circ also holds the front wheels' average rpm, and three limits are written out */
// FUNCTION: 0x5104e0
void model_tyre_system(CAR_MODEL *car_model, float *wheel_torque, float *gearbox_rpm, float *braking_force, float *wheel_resistance)
{
	DATABASE_TYRE *tyre;
	float drag_value;
	float accel;
	DATABASE_GEARBOX *gearbox;
	float surface_amplitude_value[NUM_WHEELS];
	float highest_rpm;
	float circ;
	float force_limit;
	float average_drag;
	float rpm_sign;
	float rear_rpm;
	float surface_drag_value[NUM_WHEELS];
	CAR_WHEEL *right_wheel;
	float resistance;
	float torque;
	float direction;
	int loop;
	float this_wheel_resistance;
	DATABASE_ENGINE *engine;
	float max_surface_amplitude;
	SURFACE_STRUCT *left_surface_info;
	SURFACE_STRUCT *right_surface_info;

	highest_rpm = 0.0f;
	*wheel_resistance = 0.0f;
	gearbox = current_model.gearbox_data;
	engine = current_model.engine_data;
	this_wheel_resistance = 0.0f;
	left_surface_info = get_database_track_surface_info_data(car_model->physics->wheels[0].surface_type);
	right_surface_info = get_database_track_surface_info_data(car_model->physics->wheels[1].surface_type);
	average_drag = (left_surface_info->friction + right_surface_info->friction) * 0.5f;
	surface_drag_value[0] = (average_drag - left_surface_info->friction) * model_surface_drag_distribution + left_surface_info->friction;
	surface_drag_value[1] = (average_drag - right_surface_info->friction) * model_surface_drag_distribution + right_surface_info->friction;
	surface_amplitude_value[0] = left_surface_info->bump_amplitude;
	surface_amplitude_value[1] = right_surface_info->bump_amplitude;
	left_surface_info = get_database_track_surface_info_data(car_model->physics->wheels[2].surface_type);
	right_surface_info = get_database_track_surface_info_data(car_model->physics->wheels[3].surface_type);
	average_drag = (left_surface_info->friction + right_surface_info->friction) * 0.5f;
	surface_drag_value[2] = (average_drag - left_surface_info->friction) * model_surface_drag_distribution + left_surface_info->friction;
	surface_drag_value[3] = (average_drag - right_surface_info->friction) * model_surface_drag_distribution + right_surface_info->friction;
	surface_amplitude_value[2] = left_surface_info->bump_amplitude;
	surface_amplitude_value[3] = right_surface_info->bump_amplitude;
	max_surface_amplitude = MAX(surface_amplitude_value[0], surface_amplitude_value[1]);
	max_surface_amplitude = MAX(max_surface_amplitude, surface_amplitude_value[2]);
	max_surface_amplitude = MAX(max_surface_amplitude, surface_amplitude_value[3]);
	if (max_surface_amplitude > 0.0f)
	{
		VECTOR surface_amplitude_drag;

		average_drag = (surface_drag_value[0] + surface_drag_value[1]) * 0.5f;
		average_drag += (surface_drag_value[2] + surface_drag_value[3]) * 0.5f;
		drag_value = -average_drag;
		surface_amplitude_drag.x = (float)fabs(current_model.car_velocity.x);
		surface_amplitude_drag.y = (float)fabs(current_model.car_velocity.y);
		surface_amplitude_drag.z = (float)fabs(current_model.car_velocity.z);
		surface_amplitude_drag.w = (float)fabs(current_model.car_velocity.w);
		surface_amplitude_drag.x *= drag_value;
		surface_amplitude_drag.y *= drag_value;
		surface_amplitude_drag.z *= drag_value;
		surface_amplitude_drag.w *= drag_value;
		surface_amplitude_drag.x *= current_model.car_velocity.x;
		surface_amplitude_drag.y *= current_model.car_velocity.y;
		surface_amplitude_drag.z *= current_model.car_velocity.z;
		surface_amplitude_drag.w *= current_model.car_velocity.w;
		add_dynamic_force(&car_model->physics->centre_of_gravity, &surface_amplitude_drag, 1.0f, 11, car_model->physics);
	}
	for (loop = 0; loop <= 3; loop++)
	{
		float delta_rpm;
		float steady_load;
		float wheel_velocity;
		float max_resistance_force;
		float new_rpm;
		float delta_time;

		tyre = current_model.tyre_data[AXLE(loop)];
		torque = wheel_torque[loop] * tyre->one_over_radius;
		if (!car_model->physics->wheels[loop].contact)
		{
			if (car_model->physics->wheels[loop].wheel->powered)
				car_model->physics->wheels[loop].wheel->rpm = *gearbox_rpm;
			else
				car_model->physics->wheels[loop].wheel->rpm -= get_model_delta_time() * car_model->physics->wheels[loop].wheel->rpm;
		}
		else
		{
			float delta_rpm_load;
			float drag_force;
			float slope_load;
			float circ;
			float force;

			steady_load = model_calculate_steady_state_load(car_model);
			slope_load = model_calculate_slope_load(car_model);
			delta_rpm_load = model_calculate_delta_rpm_load(car_model);
			car_model->engine_load += (steady_load + slope_load + delta_rpm_load - car_model->engine_load) * model_engine_load_rate;
			car_model->engine_load = CLAMP(car_model->engine_load, -1.0f, 1.0f);
			torque += car_model->physics->wheels[loop].wheel->ground_force;
			if (car_model->physics->wheels[loop].wheel->rpm >= 0.0f)
				direction = 1.0f;
			else
				direction = -1.0f;
			rpm_sign = direction;
			wheel_velocity = (float)fabs(car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f) * (car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f)) * (car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f)));
			drag_force = tyre->rolling_resistance * wheel_velocity;
			drag_force += surface_drag_value[loop] * 0.1f * wheel_velocity;
			drag_force = MAX(car_model_static_wheel_resistance, drag_force);
			drag_force *= rpm_sign;
			if (drag_force < -car_model_max_wheel_resistance)
				force_limit = -car_model_max_wheel_resistance;
			else
				force_limit = drag_force > car_model_max_wheel_resistance ? car_model_max_wheel_resistance : drag_force;
			force = force_limit;
			circ = tyre->radius * TWO_PI;
			max_resistance_force = (float)fabs(-(car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f) * circ) * one_over_rigid_body_delta_time * tyre->mass - torque);
			if (force < -max_resistance_force)
				resistance = -max_resistance_force;
			else
				resistance = force > max_resistance_force ? max_resistance_force : force;
			this_wheel_resistance = resistance;
		}
		torque -= braking_force[loop];
		accel = torque / ((float)fabs(car_model->gearbox_current_gearing * engine->flywheel_mass * engine->flywheel_radius) + tyre->mass);
		circ = tyre->radius * TWO_PI;
		delta_time = get_model_delta_time();
		car_model->physics->wheels[loop].wheel->delta_angle = get_model_delta_time() * (car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f) * TWO_PI);
		car_model->physics->wheels[loop].wheel->angle += car_model->physics->wheels[loop].wheel->delta_angle;
		delta_rpm = get_model_delta_time() * accel * 60.0f / circ;
		car_model->physics->wheels[loop].wheel->rpm += delta_rpm;
		if (car_model->physics->wheels[loop].wheel->powered)
		{
			float max_rpm = (float)fabs(engine->max_rpm / car_model->gearbox_current_gearing);
			*wheel_resistance += this_wheel_resistance;
			if (car_model->physics->wheels[loop].wheel->rpm < -max_rpm)
				new_rpm = -max_rpm;
			else
				new_rpm = car_model->physics->wheels[loop].wheel->rpm > max_rpm ? max_rpm : car_model->physics->wheels[loop].wheel->rpm;
			car_model->physics->wheels[loop].wheel->rpm = new_rpm;
		}
		else
			car_model->physics->wheels[loop].wheel->rpm = CLAMP(car_model->physics->wheels[loop].wheel->rpm, -5000.0f, 5000.0f);
	}
	if (car_model->gear)
	{
		switch (gearbox->diff_type)
		{
			case 1:
			case 2:
			case 3:
				switch (gearbox->drive_type)
				{
					case 1:
						highest_rpm = car_model->physics->wheels[0].wheel->rpm + car_model->physics->wheels[1].wheel->rpm;
						highest_rpm *= 0.5f;
						break;
					case 2:
						highest_rpm = car_model->physics->wheels[2].wheel->rpm + car_model->physics->wheels[3].wheel->rpm;
						highest_rpm *= 0.5f;
						break;
					case 3:
					default:
					{
						CAR_WHEEL *left_wheel;

						left_wheel = car_model->physics->wheels[0].wheel;
						right_wheel = car_model->physics->wheels[1].wheel;
						circ = (left_wheel->rpm + right_wheel->rpm) * 0.5f;
						left_wheel = car_model->physics->wheels[2].wheel;
						rear_rpm = (left_wheel->rpm + car_model->physics->wheels[3].wheel->rpm) * 0.5f;
						highest_rpm = MAX(circ, rear_rpm);
						break;
					}
				}
				break;
		}
	}
	*gearbox_rpm = highest_rpm;
	switch (gearbox->drive_type)
	{
		case 1:
			tyre = current_model.tyre_data[1];
			break;
		default:
			tyre = current_model.tyre_data[2];
			break;
	}
	car_model->speed = tyre->radius * TWO_PI * *gearbox_rpm * (1.0f / 60.0f);
}

// FUNCTION: 0x510dc0
void model_wheel_skid_status(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(current_model.car_player_index);
	int wheel_loop;

	for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
	{
		car->skid_status[wheel_loop] = 0;
		if ((float)fabs(car_model->physics->wheels[wheel_loop].wheel->rpm) > 300.0 || (float)fabs(car->speed) > 5.0f)
		{
			float skid_value;

			skid_value = get_car_wheel_longitudinal_slip_value(car_model, wheel_loop);
			if (skid_value > car_wheel_minimum_longitudinal_slip_before_skid_dust)
				car->skid_status[wheel_loop] = 1;
			if (skid_value > car_wheel_minimum_longitudinal_slip_before_skid_mark)
				car->skid_status[wheel_loop] = 2;
			skid_value = get_car_wheel_lateral_slip_value(car_model, wheel_loop);
			if (skid_value > car_wheel_minimum_lateral_slip_before_skid_dust)
				car->skid_status[wheel_loop] = 1;
			if (skid_value > car_wheel_minimum_lateral_slip_before_skid_mark)
				car->skid_status[wheel_loop] = 3;
		}
	}
}

// FUNCTION: 0x510ee0
void model_traction_system(CAR_MODEL *car_model)
{
	int loop;
	float ground_speed;
	int traction_control_flag;
	int anti_lock_brakes_flag;
	float speed_value;
	float traction_control_cut_in;
	float abs_cut_in;
	float wheel_speed;

	car_model->anti_wheelspin = 0;
	car_model->anti_wheelskid = 0;
	abs_cut_in = model_abs_cut_in;
	speed_value = (1.0f - (float)fabs(car_model->speed) * 0.01f) * abs_cut_in;
	traction_control_cut_in = CLAMP(speed_value, 4.0f, abs_cut_in);
	traction_control_flag = get_car_model_traction_control_enabled(car_model) != 0;
	/* source uncertain (docs/uncertain-matches.md): the cast */
	anti_lock_brakes_flag = (unsigned char)(get_car_model_anti_lock_brakes_enabled(car_model) != 0);
	if (((CAR_ENTITY *)current_model.car_en->data)->control_type == 1)
		traction_control_flag = 0;
	for (loop = 0; loop <= 3; loop++)
	{
		VECTOR angular;
		DATABASE_TYRE *tyre;
		float delta_rpm;
		VECTOR velocity;

		tyre = current_model.tyre_data[AXLE(loop)];
		vector_xyz_cross_product_function(&angular, &car_model->physics->wheels[loop].offset, &car_model->physics->state->angular_velocity[0]);
		VECTOR_ADD(velocity, car_model->physics->state->velocity[0], angular);
		ground_speed = vector_xyz_dot_product_function(&velocity, &car_model->physics->wheels[loop].wheel->forward);
		wheel_speed = tyre->radius * TWO_PI * (car_model->physics->wheels[loop].wheel->rpm * (1.0f / 60.0f));
		car_model->physics->wheels[loop].traction_type = 0;
		if (wheel_speed > 0.0f && ground_speed > 0.0f && wheel_speed > ground_speed)
		{
			if (car_model->physics->wheels[loop].wheel->longitudinal_slip > traction_control_cut_in)
			{
				if (car_model->physics->wheels[loop].wheel->powered)
				{
					car_model->physics->wheels[loop].traction_type = 2;
					if (traction_control_flag)
					{
						wheel_speed = (1.0f + traction_control_cut_in * 0.01f) * ground_speed;
						delta_rpm = wheel_speed * 60.0f * (1.0f / TWO_PI) * tyre->one_over_radius;
						delta_rpm = MIN(car_model->physics->wheels[loop].wheel->rpm, delta_rpm);
						car_model->physics->wheels[loop].wheel->rpm = delta_rpm;
						car_model->anti_wheelspin = 1;
					}
				}
			}
		}
		else if (wheel_speed > 0.0f && ground_speed > 1.0f && wheel_speed < ground_speed)
		{
			if (car_model->physics->wheels[loop].wheel->longitudinal_slip > abs_cut_in)
			{
				car_model->physics->wheels[loop].traction_type = 3;
				if (anti_lock_brakes_flag)
				{
					if (!(loop > 1 && 0.0f < car_model->hand_brake_position))
					{
						wheel_speed = (1.0f - abs_cut_in * 0.01f) * ground_speed;
						delta_rpm = wheel_speed * 60.0f * (1.0f / TWO_PI) * tyre->one_over_radius;
						delta_rpm = MAX(car_model->physics->wheels[loop].wheel->rpm, delta_rpm);
						car_model->physics->wheels[loop].wheel->rpm = delta_rpm;
						car_model->anti_wheelskid = 1;
					}
				}
			}
		}
		else if (wheel_speed > 0.0f && ground_speed < 0.0f)
		{
			if (car_model->physics->wheels[loop].wheel->longitudinal_slip > traction_control_cut_in)
			{
				car_model->physics->wheels[loop].traction_type = 2;
				if (car_model->physics->wheels[loop].wheel->powered)
				{
					if (traction_control_flag)
					{
						wheel_speed = ground_speed - traction_control_cut_in * 0.01f * ground_speed;
						delta_rpm = wheel_speed * 60.0f * (1.0f / TWO_PI) * tyre->one_over_radius;
						delta_rpm = MIN(car_model->physics->wheels[loop].wheel->rpm, delta_rpm);
						car_model->physics->wheels[loop].wheel->rpm = delta_rpm;
						car_model->anti_wheelspin = 1;
					}
				}
			}
		}
		else if (wheel_speed < 0.0f && ground_speed < -5.0f && wheel_speed > ground_speed)
		{
			if (car_model->physics->wheels[loop].wheel->longitudinal_slip > abs_cut_in)
			{
				car_model->physics->wheels[loop].traction_type = 3;
				if (anti_lock_brakes_flag)
				{
					if (!(loop > 1 && 0.0f < car_model->hand_brake_position))
					{
						wheel_speed = ground_speed - abs_cut_in * 0.01f * ground_speed;
						delta_rpm = wheel_speed * 60.0f * (1.0f / TWO_PI) * tyre->one_over_radius;
						delta_rpm = MIN(car_model->physics->wheels[loop].wheel->rpm, delta_rpm);
						car_model->physics->wheels[loop].wheel->rpm = delta_rpm;
						car_model->anti_wheelskid = 1;
					}
				}
			}
		}
		else if (wheel_speed < 0.0f && ground_speed < 0.0f && wheel_speed < ground_speed)
		{
			if (car_model->physics->wheels[loop].wheel->longitudinal_slip > traction_control_cut_in)
			{
				car_model->physics->wheels[loop].traction_type = 3;
				if (traction_control_flag)
				{
					wheel_speed = ground_speed + traction_control_cut_in * 0.01f * ground_speed;
					delta_rpm = wheel_speed * 60.0f * (1.0f / TWO_PI) * tyre->one_over_radius;
					delta_rpm = MAX(car_model->physics->wheels[loop].wheel->rpm, delta_rpm);
					car_model->physics->wheels[loop].wheel->rpm = delta_rpm;
					car_model->anti_wheelspin = 1;
				}
			}
		}
	}
}

// FUNCTION: 0x511500
float model_aerodynamics_system(int iteration, CAR_MODEL *car_model, VECTOR *velocity, int apply_forces_flag)
{
	float wind_force;
	float en_offset;
	float effect;
	float total_interpolant;
	float air_speed;
	VECTOR relative_wind_direction;
	ENTITY *en;
	CAR_STATE *car;
	DATABASE_BODY *body;
	VECTOR actual_force;
	float offset_difference;
	PHYSICS_AEROFOIL *aerofoil;
	VECTOR model_relative_wind_direction;
	float downforce_component;
	float scale;
	float offset;

	car = CAR_STATE_PTR(car_model->physics->index);
	body = car->body;
	car_model->slip_streaming_effect = 0.0f;
	en = fn_get_entity_child_pred[car_model->physics->en->type][LIST_TYPE_SESSION_CAR](car_model->physics->en, LIST_TYPE_SESSION_CAR);
	total_interpolant = CAR_DATA(car_model)->total_interpolant;
	offset = get_car_offset_from_centre_line(car_model->physics->en);
	while (en)
	{
		if (((CAR_ENTITY *)en->data)->total_interpolant > total_interpolant)
		{
			float distance;

			distance = get_track_distance_between_car_and_car_ahead(car_model->physics->en, en);
			if (distance < 45.0f)
			{
				en_offset = get_car_offset_from_centre_line(en);
				offset_difference = (float)fabs(en_offset - offset);
				if (offset_difference <= 2.0)
				{
					if (distance > 22.5)
						effect = 1.0f - CLAMP((distance - 22.5f) / 22.5f, 0.0f, 1.0f);
					else
						effect = 1.0f;
					effect *= CLAMP(1.0f - offset_difference / 2.0f, 0.0f, 1.0f);
					car_model->slip_streaming_effect = effect;
					if (!iteration && get_physics_system_state() != 5 && (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER || CAR_DATA(car_model)->control_type == 1)
						&& car_model->slip_streaming_effect > 0.0f && car_model->physics->active_flag)
						notify_entity(12, get_gameplay_entity(), car_model->physics->en, en, car_model->slip_streaming_effect);
					break;
				}
			}
		}
		en = fn_get_entity_child_pred[en->type][LIST_TYPE_SESSION_CAR](en, LIST_TYPE_SESSION_CAR);
	}
	relative_wind_direction.x = car->slip_stream_wind.x - velocity->x;
	relative_wind_direction.y = car->slip_stream_wind.y - velocity->y;
	relative_wind_direction.z = car->slip_stream_wind.z - velocity->z;
	relative_wind_direction.w = car->slip_stream_wind.w - velocity->w;
	air_speed = vector_xyz_magnitude(&relative_wind_direction);
	if (air_speed > 0.0f)
		vector_xyz_normalise_given_magnitude_function(&relative_wind_direction, &relative_wind_direction, air_speed);
	wind_force = air_speed * air_speed * (physics_air_density * 0.5f);
	multiply_3d_transpose_matrix_vector(&model_relative_wind_direction, &car_model->physics->state->attitude[0], &relative_wind_direction);
	downforce_component = 0.0f;
	for (aerofoil = body->aerofoil_list; aerofoil; aerofoil = aerofoil->next)
	{
		float dot = vector_xyz_dot_product_function(&aerofoil->normal, &model_relative_wind_direction);

		if (dot < 0.0f)
		{
			VECTOR position;

			actual_force.x = body->model_cd_factor * wind_force * dot * aerofoil->area * aerofoil->normal.x;
			actual_force.y = body->model_downforce_factor * wind_force * dot * aerofoil->area * aerofoil->normal.y;
			actual_force.z = body->model_cd_factor * wind_force * dot * aerofoil->area * aerofoil->normal.z;
			downforce_component += actual_force.y;
			if (apply_forces_flag)
			{
				multiply_3d_matrix_vector(&actual_force, &car_model->physics->state->attitude[0], &actual_force);
				vector_xyzw_interpolate_function(&position, &aerofoil->tl_position, &aerofoil->br_position, 0.5f);
				multiply_3d_matrix_vector(&position, &car_model->physics->state->attitude[0], &position);
				scale = get_model_delta_time() / rigid_body_delta_time;
				add_dynamic_force(&position, &actual_force, scale, 14, car_model->physics);
			}
		}
	}
	return downforce_component;
}

// FUNCTION: 0x5118c0
int car_model_automatic_gearbox(CAR_MODEL *car_model, int model_inputs, float this_rpm, int current_gear)
{
	DATABASE_ENGINE *engine = current_model.engine_data;
	float lower_rpm;
	float this_gearing;
	float lower_power;
	float upper_power;
	float upper_rpm;
	float upper_gearing;
	float this_power;
	DATABASE_SETUP *car_setup = current_model.setup_data;
	float lower_gearing;

	current_gear++;
	if (current_gear == 1)
		return 0x80;
	lower_rpm = 3.402823466e+38f;
	lower_power = -10000.0f;
	upper_power = -10000.0f;
	lower_gearing = car_setup->gearing[current_gear - 1];
	this_gearing = car_setup->gearing[current_gear];
	upper_gearing = car_setup->gearing[current_gear + 1];
	this_power = get_model_engine_power(engine, this_rpm);
	this_power = this_power * this_rpm / 5252.0f;
	if (car_model->clutch_position > 0.99f || car_model->hand_brake_position > 0.0f)
	{
		if (current_gear - 1 > 1)
		{
			lower_rpm = this_rpm / this_gearing * lower_gearing;
			lower_power = get_model_engine_power(engine, lower_rpm);
			lower_power = lower_power * lower_rpm / 5252.0f;
		}
		if (current_gear >= 2 && current_gear < car_setup->number_of_gears - 1)
		{
			upper_rpm = this_rpm / this_gearing * upper_gearing;
			upper_power = get_model_engine_power(engine, upper_rpm);
			upper_power = upper_power * upper_rpm / 5252.0f;
		}
	}
	if (current_model.car_attitude.zv.y > 0.0f)
	{
		float slope = current_model.car_attitude.zv.y;
		float angle = CLAMP(slope, -1.0f, 1.0f);

		slope = (float)asin(angle) * 0.2f;
		lower_power *= 1.0f + slope;
		upper_power *= 1.0f - slope;
	}
	if (lower_power > this_power)
	{
		if (lower_rpm < engine->peak_power_rpm && current_gear - 1 > 1)
			return 0x100;
	}
	else if (upper_power > this_power || this_rpm > engine->max_rpm * 0.95f)
	{
		if (current_gear >= 2 && current_gear < car_setup->number_of_gears - 1)
			return 0x80;
	}
	return 1;
}

// FUNCTION: 0x511aa0
void move_steering_towards(CAR_MODEL *car_model, float target, float *heading, float *delta, float speed, float car_speed, float time)
{
	float max = time * speed;

	*delta = target - *heading;
	*delta = CLAMP(*delta, -max, max);
	*heading += *delta;
}

// FUNCTION: 0x511b10
float get_model_engine_power(DATABASE_ENGINE *engine, float rpm)
{
	int index = (int)(engine->max_rpm * 0.001f);
	float torque;
	float rpm_index = rpm * 0.001f;

	torque = get_interpolated_graph_value(engine->torque_array, rpm_index, index) * engine->torque_modifier;

	if (rpm > engine->max_rpm)
		torque = (-300.0f - engine->torque_array[index]) * ((rpm - engine->max_rpm) * 0.001f) + engine->torque_array[index];
	return torque;
}

// FUNCTION: 0x511b90
int get_car_controller_type(ENTITY *en)
{
	int player_index = ((DRIVER_ENTITY *)fn_get_entity_parent[en->type][LIST_TYPE_CAR](en, LIST_TYPE_CAR)->data)->player_index;

	if (((CAR_ENTITY *)en->data)->control_type != CONTROL_TYPE_PLAYER)
		return 2;
	if (get_replay_mode() == REPLAY_MODE_PLAYING || get_replay_state() == 1)
		return get_replay_player_data_b4(((CAR_MODEL *)((CAR_ENTITY *)en->data)->car_model)->physics->index);
	return get_driver_profile_controller_type(player_index);
}

// FUNCTION: 0x511c10
float get_car_model_throttle_position_for_given_acceleration(CAR_MODEL *car_model, float acceleration)
{
	DATABASE_TYRE *tyre = get_car_entity_powered_tyre_data(car_model->physics->en);
	float result = 1.0f;
	DATABASE_ENGINE *engine = CAR_DATABASE(car_model)->engine;
	float wanted_power = car_model->physics->mass * 0.25f * acceleration;
	float position = 0.0f;
	int loop;
	float old_position = car_model->accelerator_position;
	float power;

	for (loop = 0; loop < 11; loop++)
	{
		car_model->accelerator_position = position;
		model_engine_system(car_model, engine, position, 0.0f, &power, &car_model->flywheel_rpm);
		if (power >= wanted_power)
		{
			result = position;
			break;
		}
		position += 0.1f;
	}
	car_model->accelerator_position = old_position;
	return CLAMP(result, 0.0f, 1.0f);
}

// FUNCTION: 0x511cf0
float get_car_model_camera_shake_additional_height(CAR_MODEL *car_model)
{
	float ratio;
	int vertex = CAR_DATA(car_model)->current_vertex;
	float result;
	float offset;
	float height;
	float height1 = 0.0f;
	float height2;
	float scale;

	height2 = 0.0f;
	if (car_model->physics->wheels[2].contact)
		height1 = car_model->physics->wheels[2].unknown_f0;
	if (car_model->physics->wheels[3].contact)
		height2 = car_model->physics->wheels[3].unknown_f0;
	height = height1;
	if (height == 0.0f)
		height = height2;
	offset = CAR_DATA(car_model)->offset;
	ratio = offset / do_not_use_externd_ai_track->widths[vertex];
	scale = (float)fabs(ratio);
	result = CLAMP(scale, 0.0f, 1.0f);
	scale = result;
	scale *= scale;
	height *= scale;
	return height;
}

// FUNCTION: 0x511de0
void model_calculate_wheel_spacing(CAR_MODEL *car_model)
{
	int loop;
	int index;
	float wheel_spacing;

	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		wheel_spacing = 0.0f;
		for (index = 0; index < NUM_DEPTHS; index++)
		{
			car_model->physics->wheels[loop].position[index].x = car_model->physics->wheels[loop].wheel->position.x;
			car_model->physics->wheels[loop].position[index].x += wheel_spacing;
		}
	}
}

// FUNCTION: 0x511e40
float model_calculate_steady_state_load(CAR_MODEL *car_model)
{
	float load;

	if (car_model->gear)
		load = car_model->clutch_position * car_model->clutch_position * car_model->clutch_position * MAX(car_model->accelerator_position, car_model->brake_position) * model_engine_load_steady_effect;
	else
		load = MAX(car_model->accelerator_position, car_model->brake_position) * model_engine_load_steady_effect;
	return load;
}

// FUNCTION: 0x511ec0
float model_calculate_slope_load(CAR_MODEL *car_model)
{
	float load = 0.0f;

	if (car_model->gear)
	{
		load = car_model->physics->state->attitude[0].zv.y;
		load = car_model->clutch_position * car_model->clutch_position * car_model->clutch_position * load * model_engine_load_slope_effect;
	}
	return load;
}

// FUNCTION: 0x511f00
float model_calculate_delta_rpm_load(CAR_MODEL *car_model)
{
	DATABASE_ENGINE *engine = CAR_DATABASE(car_model)->engine;
	float time;
	float rpm_load;
	float load = 0.0f;

	if (get_model_delta_time() > 0.0f)
	{
		float delta_rpm;

		delta_rpm = car_model->flywheel_rpm - car_model->last_flywheel_rpm;
		time = get_model_delta_time() * 6000.0f;
		rpm_load = delta_rpm / time;
		rpm_load = car_model->flywheel_rpm / engine->max_rpm * rpm_load * model_engine_load_delta_rpm_effect;
		load = MAX(rpm_load, 0.0f);
	}
	return load;
}

// FUNCTION: 0x511fb0
void update_car_model_grip(CAR_MODEL *car_model)
{
	int wheel_loop;
	float speed;
	int surface;
	float current_grip;
	float delta;
	float value;
	float grip;
	float steering;
	float desired_grip;
	DATABASE_TYRE *tyre;
	float dot;
	float minimum_grip;

	get_car_model_drive_type(car_model);
	wheel_loop = 2;
	tyre = current_model.tyre_data[2];
	surface = *(int *)((char *)(get_gameflow_current_track_element() + 1) + 0x54);
	switch (surface)
	{
		case 1:
			grip = tyre->offroad_magic_grip_number;
			grip *= (1.0f + car_model->physics->wheels[2].wheel->nitro_grip);
			break;
		case 2:
		case 3:
		default:
			grip = tyre->road_magic_grip_number;
			grip *= (1.0f + car_model->physics->wheels[wheel_loop].wheel->nitro_grip);
			break;
	}
	current_grip = car_model->physics->wheels[wheel_loop].wheel->grip;
	minimum_grip = model_minimum_grip_ratio * grip;
	steering = (float)fabs(car_model->steering_position);
	steering *= 1.0f - model_accelerator_grip_effect + model_accelerator_grip_effect * car_model->accelerator_position;
	delta = current_grip - minimum_grip;
	desired_grip = grip - delta * steering;
	if (desired_grip < grip)
		speed = model_grip_loss_speed;
	else
		speed = model_grip_recovery_speed;
	dot = vector_xyz_dot_product_function(&current_model.car_velocity, &current_model.car_attitude.xv);
	if (car_model->steering_position == 0.0f)
	{
		float maximum;

		maximum = 50.0f;
		value = CLAMP(speed / maximum, 0.0f, 0.25f);
		desired_grip = (1.0f + value) * grip;
		speed = model_grip_recovery_speed;
	}
	else if (car_model->steering_position * dot > 0.0f && (float)fabs(car_model->steering_position) > 0.05f)
	{
		desired_grip = grip;
		speed = model_counter_steer_grip_speed;
	}
	delta = (desired_grip - current_grip) * speed;
	current_grip += delta * get_model_delta_time();
	car_model->physics->wheels[wheel_loop].wheel->grip = current_grip;
	wheel_loop += 1;
	car_model->physics->wheels[wheel_loop].wheel->grip = current_grip;
	tyre = current_model.tyre_data[1];
	wheel_loop = 0;
	car_model->physics->wheels[wheel_loop].wheel->grip = ((1.0f - car_model->accelerator_position) * model_lift_off_grip_effect + 1.0f) * tyre->road_magic_grip_number;
	car_model->physics->wheels[wheel_loop + 1].wheel->grip = car_model->physics->wheels[wheel_loop].wheel->grip;
}

// FUNCTION: 0x512240
void update_multiplayer_catchup(void)
{
	float distance;
	float loser_adjustment;
	CAR_MODEL *model1;
	float max_range;
	ENTITY *en2;
	float interpolant2;
	CAR_ENTITY *car1;
	float result;
	float leader_adjustment;
	ENTITY *en1;
	float min_range;
	SESSION_ENTITY *session;
	float strength;
	float interpolant1;
	ENTITY *en;
	CAR_MODEL *model2;
	CAR_ENTITY *car2;

	if (get_gameflow_gameflow_type() != 3)
		return;
	en = get_session_entity();
	session = en->data;
	min_range = session->catchup_min_range;
	max_range = session->catchup_max_range;
	loser_adjustment = session->catchup_loser_power_adjustment;
	leader_adjustment = session->catchup_leader_power_adjustment;
	en1 = ((SESSION_ENTITY *)get_session_entity()->data)->player_cars[0];
	en2 = ((SESSION_ENTITY *)get_session_entity()->data)->player_cars[1];
	car1 = en1->data;
	car2 = en2->data;
	model2 = (CAR_MODEL *)car2->car_model;
	model1 = (CAR_MODEL *)car1->car_model;
	interpolant1 = car1->total_interpolant;
	interpolant2 = car2->total_interpolant;
	distance = (float)fabs(interpolant1 - interpolant2);
	distance *= do_not_use_externd_ai_track->length;
	distance = CLAMP(distance, 0.0f, max_range);
	strength = (distance - min_range) / (max_range - min_range);
	result = CLAMP(strength, 0.0f, 1.0f);
	strength = result;
	if (interpolant1 > interpolant2)
	{
		model1->multiplayer_catchup = leader_adjustment * strength;
		model2->multiplayer_catchup = loser_adjustment * strength;
	}
	else
	{
		model2->multiplayer_catchup = leader_adjustment * strength;
		model1->multiplayer_catchup = loser_adjustment * strength;
	}
}

// FUNCTION: 0x512390
float get_model_delta_time(void)
{
	return model_delta_time;
}

// FUNCTION: 0x5123a0
void set_model_delta_time(float time)
{
	time = CLAMP(time, 0.0f, 0.1f);
	model_delta_time = time;
}

// FUNCTION: 0x5123f0
LINKED_LIST *get_car_model_list(void)
{
	return car_model_list;
}

// FUNCTION: 0x512400
int get_car_model_drive_type(CAR_MODEL *car_model)
{
	return CAR_DATABASE(car_model)->gearbox->drive_type;
}

// FUNCTION: 0x512420
int check_powered_wheels_have_traction(CAR_MODEL *car_model)
{
	int contact = 0;
	int spinning = 0;
	int drive_type = get_car_model_drive_type(car_model);
	int result;

	contact = spinning;
	switch (drive_type)
	{
		case 1:
			if (car_model->physics->wheels[0].traction_type == 2 || car_model->physics->wheels[1].traction_type == 2)
				spinning = 1;
			contact = car_model->physics->wheels[0].contact || car_model->physics->wheels[1].contact ? 1 : 0;
			break;
		case 2:
		case 3:
			if (car_model->physics->wheels[2].traction_type == 2 || car_model->physics->wheels[3].traction_type == 2)
				spinning = 1;
			else
				spinning = 0;
			contact = car_model->physics->wheels[2].contact || car_model->physics->wheels[3].contact;
			break;
		default:
#line 6728 "\fr3\source\model\model.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown gearbox drive type %d", drive_type);
			break;
	}
	if (contact)
	{
		if (spinning)
			return 1;
	}
	else
		return 2;
	return 3;
}

// FUNCTION: 0x512540
void set_car_model_performance_tuning_value(CAR_MODEL *car_model, int type, float value)
{
	car_model->performance_tuning_values[type] = value;
}

// FUNCTION: 0x512560
float get_car_model_performance_tuning_value(CAR_MODEL *car_model, int type)
{
	return car_model->performance_tuning_values[type];
}

// FUNCTION: 0x512570
void set_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type, int flag)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	car->gameplay_modification_flags[type] = flag;
}

// FUNCTION: 0x5125a0
int get_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	return car->gameplay_modification_flags[type];
}

// FUNCTION: 0x5125e0
void set_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type, int flag)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	car->gameplay_modification_overrides[type] = flag;
}

// FUNCTION: 0x512610
int get_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	return car->gameplay_modification_overrides[type];
}

// FUNCTION: 0x512650
float get_car_wheel_longitudinal_slip_value(CAR_MODEL *car_model, int wheel)
{
	float slip = car_model->physics->wheels[wheel].wheel->longitudinal_slip * 0.01f;

	return CLAMP(slip, 0.0f, 1.0f);
}

// FUNCTION: 0x5126e0
float get_car_wheel_lateral_slip_value(CAR_MODEL *car_model, int wheel)
{
	float slip = DEG(car_model->physics->wheels[wheel].wheel->lateral_slip) / 90.0f;

	return CLAMP(slip, 0.0f, 1.0f);
}

// FUNCTION: 0x512770
float get_model_max_wheel_angle(DATABASE_CONTROL *control, float speed)
{
	float max_speed;
	float *array = get_database_control_wheel_angle_array(control, &max_speed);
	float index = (float)fabs(speed) * 10.0f / max_speed;

	return RAD(get_interpolated_graph_value(array, index, 9));
}

// FUNCTION: 0x5127b0
float get_model_max_steering_angle(DATABASE_CONTROL *control, float speed)
{
	float result;
	float index;
	float max_speed;
	float *array;

	array = get_database_control_steering_angle_array(control, &max_speed);
	index = (float)fabs(speed) * 10.0f / max_speed;
	result = get_interpolated_graph_value(array, index, 9);
	result = RAD(result);
	result *= control->steering_angle_scale;
	return result;
}

// FUNCTION: 0x512800
float get_model_max_steering_speed(DATABASE_CONTROL *control, float speed)
{
	float *array;
	float result;
	float index;
	float max_speed;

	array = get_database_control_steering_speed_array(control, &max_speed);
	index = (float)fabs(speed) * 10.0f / max_speed;
	result = get_interpolated_graph_value(array, index, 9);
	result *= control->steering_speed_scale;
	return RAD(result);
}

// FUNCTION: 0x512850
float get_model_dpad_steering_input(DATABASE_CONTROL *control, float input)
{
	float *array = get_database_control_dpad_input_array(control);
	float index = (float)fabs(input) * 10.0f;
	float result = get_interpolated_graph_value(array, index, 9);

	result *= SIGN(input);
	return result;
}

// FUNCTION: 0x5128c0
float get_model_joypad_steering_input(DATABASE_CONTROL *control, float input)
{
	float *array = get_database_control_joypad_input_array(control);
	float index = (float)fabs(input) * 10.0f;
	float result = get_interpolated_graph_value(array, index, 9);

	result *= SIGN(input);
	return result;
}

// FUNCTION: 0x512930
void set_car_model_simulation_mode(CAR_MODEL *car_model, int mode)
{
	car_model->simulation_mode = mode;
}

// FUNCTION: 0x512940
int get_car_model_simulation_mode(CAR_MODEL *car_model)
{
	return car_model->simulation_mode;
}

// FUNCTION: 0x512950
int get_car_model_automatic_gearbox_enabled(CAR_MODEL *car_model)
{
	int enabled = 0;

	if (get_driver_profile_automatic_gearbox_enabled())
		enabled = 1;
	if (CAR_DATA(car_model)->control_type == 1 || CAR_DATA(car_model)->control_type == 2)
		enabled = 1;
	return enabled;
}

// FUNCTION: 0x512990
int get_car_model_traction_control_enabled(CAR_MODEL *car_model)
{
	return CAR_DATABASE(car_model)->gearbox->anti_wheelspin != 0;
}

// FUNCTION: 0x5129c0
int get_car_model_anti_lock_brakes_enabled(CAR_MODEL *car_model)
{
	return current_model.gearbox_data->anti_wheelskid != 0;
}

// FUNCTION: 0x5129e0
void fade_out_car_model(int *index)
{
	ENTITY *en = ((SESSION_CARS *)get_session_entity()->data)->cars[*index];
	CAR_MODEL *car_model = (CAR_MODEL *)((CAR_ENTITY *)en->data)->car_model;

	if (car_model)
		assign_object_fader(en, 4, 0.75f, 1.0f, 0.0f, 1.0f, reset_car_model_event, car_model);
}

// FUNCTION: 0x512a30
void reset_car_model_event(void *data)
{
	CAR_MODEL *car_model = data;
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	reset_car_model(car_model, car->total_interpolant, 0.0f);
	assign_object_fader(car_model->physics->en, 2, 0.75f, 1.0f, 0.0f, 1.0f, NULL, NULL);
}

// FUNCTION: 0x512a90
void reset_car_model(CAR_MODEL *car_model, float total_interpolant, float offset)
{
	VECTOR direction;
	float normalised_interpolant = normalise_interpolant(total_interpolant);
	int vertex = calc_current_vertex(normalised_interpolant, 0);

	get_tangent_on_centre_line_at_param(normalised_interpolant, vertex, &direction);
	initialise_car_model(car_model, total_interpolant, offset, &direction, NULL);
}

// FUNCTION: 0x512ae0
void stop_car_model(CAR_MODEL *car_model)
{
	int loop;

	car_model->speed = 0.0f;
	for (loop = 0; loop < NUM_DEPTHS; loop++)
	{
		car_model->physics->state->velocity[loop].x = 0.0f;
		car_model->physics->state->velocity[loop].y = 0.0f;
		car_model->physics->state->velocity[loop].z = 0.0f;
		car_model->physics->state->velocity[loop].w = 0.0f;
	}
	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		car_model->physics->wheels[loop].wheel->rpm = 0.0f;
		car_model->physics->wheels[loop].contact = 1;
	}
	clear_car_model_inputs(car_model);
}

// FUNCTION: 0x512b80
int set_body_mounting_angle(DATABASE_BODY *body, int type, float angle)
{
	PHYSICS_AEROFOIL *aerofoil;

	for (aerofoil = body->aerofoil_list; aerofoil; aerofoil = aerofoil->next)
	{
		if (aerofoil->type == type)
		{
			VECTOR normal;
			VECTOR top_centre;
			VECTOR new_top_centre;
			VECTOR bottom_centre;
			float length;
			float width;

			vector_xyzw_interpolate_function(&top_centre, &aerofoil->original_tl_position, &aerofoil->original_tr_position, 0.5f);
			vector_xyzw_interpolate_function(&bottom_centre, &aerofoil->bl_position, &aerofoil->br_position, 0.5f);
			width = vector_xyz_range(&aerofoil->original_tl_position, &aerofoil->original_tr_position);
			length = vector_xyz_range(&top_centre, &bottom_centre);
			get_vector_from_heading_and_pitch(&aerofoil->normal, 0.0f, angle + PI * 0.5f);
			get_vector_from_heading_and_pitch(&normal, 0.0f, angle);
			VECTOR_SCALE_ADD(new_top_centre, normal, length, bottom_centre);
			VECTOR_SUBTRACT(normal, aerofoil->original_tl_position, aerofoil->original_tr_position);
			vector_xyz_safe_normalise_function(&normal, &normal);
			VECTOR_SCALE_ADD(aerofoil->tl_position, normal, width * 0.5f, new_top_centre);
			VECTOR_SCALE_ADD(aerofoil->tr_position, normal, width * -0.5f, new_top_centre);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: 0x512d10
int get_body_mounting_angle(DATABASE_BODY *body, int type, float *angle)
{
	PHYSICS_AEROFOIL *aerofoil = body->aerofoil_list;

	while (aerofoil)
	{
		if (aerofoil->type == type)
		{
			*angle = get_vector_pitch(&aerofoil->normal);
			*angle = -(1.5707964f - *angle);
			return 1;
		}
		aerofoil = aerofoil->next;
	}
	return 0;
}

// FUNCTION: 0x512d50
void output_model_values_to_entity(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);
	float speed;
	VECTOR motion_vector;
	int loop;
	float time;

	copy_matrix(&CAR_DATA(car_model)->viewpoint, &car_model->physics->state->attitude[0]);
	CAR_DATA(car_model)->viewpoint.position = car_model->physics->state->position[0];
	CAR_DATA(car_model)->velocity = car_model->physics->state->velocity[0];
	CAR_DATA(car_model)->engine_rpm = car_model->flywheel_rpm;
	CAR_DATA(car_model)->wheel_heading = car_model->wheel_heading;
	speed = vector_xyz_dot_product_function(&car_model->physics->state->velocity[0], &car_model->physics->state->attitude[0].yv);
	motion_vector.x = car_model->physics->state->attitude[0].yv.x * -speed + car_model->physics->state->velocity[0].x;
	motion_vector.y = car_model->physics->state->attitude[0].yv.y * -speed + car_model->physics->state->velocity[0].y;
	motion_vector.z = car_model->physics->state->attitude[0].yv.z * -speed + car_model->physics->state->velocity[0].z;
	motion_vector.w = car_model->physics->state->attitude[0].yv.w * -speed + car_model->physics->state->velocity[0].w;
	speed = vector_xyz_magnitude(&motion_vector) / model_speed_scale;
	CAR_DATA(car_model)->speed = speed;
	car->average_speed = 100.0f;
	for (loop = 0; loop < NUM_WHEELS; loop++)
	{
		car->wheel_camber[loop] = car_model->physics->wheels[loop].wheel->camber;
		car->wheel_heading[loop] = car_model->physics->wheels[loop].wheel->heading;
		car->wheel_height[loop] = car_model->physics->wheels[loop].position[0].y;
		car->wheel_rpm[loop] = car_model->physics->wheels[loop].wheel->rpm;
	}
	car->speed = speed;
	car->flywheel_rpm = car_model->flywheel_rpm;
	car->gear = car_model->gear;
	if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER && !gameplay_get_car_player_id(car_model->physics->en))
		time = get_model_delta_time();
}

// FUNCTION: 0x512f60
void start_car_model_super_start(CAR_MODEL *car_model, int type)
{
	switch (type)
	{
		case 1:
			car_model->super_start_type = 1;
			car_model->super_start_strength = super_start_good_strength;
			car_model->super_start_timer = super_start_good_time;
			return;
		case 4:
			car_model->super_start_type = 4;
			car_model->super_start_strength = super_start_perfect_strength;
			car_model->super_start_timer = super_start_perfect_time;
			break;
		case 2:
			car_model->super_start_type = 2;
			car_model->super_start_strength = super_start_high_rpm_strength;
			car_model->super_start_timer = super_start_high_rpm_time;
			return;
		case 3:
			car_model->super_start_type = 3;
			car_model->super_start_strength = super_start_low_rpm_strength;
			car_model->super_start_timer = super_start_low_rpm_time;
			return;
		default:
#line 7665 "\fr3\source\model\model.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown super start type %d", type);
			break;
	}
}

// FUNCTION: 0x513000
void model_update_force_feedback(CAR_MODEL *car_model)
{
	int wheel_loop;
	float max_speed;
	float right_feedback_force;
	float feedback_force;
	int surface_scale_bumps;
	float max_slip;
	CAR_STATE *car;
	DATABASE_ENGINE *engine;
	float left_feedback_force;
	float speed_value;
	float surface_drag;
	SURFACE_STRUCT *left_surface;
	int rumble;
	SURFACE_STRUCT *right_surface;
	float value;

	car = CAR_STATE_PTR(car_model->physics->index);
	engine = car->engine;
	max_speed = 100.0f;
	speed_value = (float)fabs(car_model->speed) / max_speed;
	if ((car_model->physics->wheels[0].contact || car_model->physics->wheels[1].contact) && (float)fabs(car_model->speed) > 1.0f)
	{
		feedback_force = 0.0f;
		if (car_model->physics->wheels[0].contact)
			feedback_force += car_model->physics->wheels[0].wheel->lateral_force * SIGN(car_model->physics->wheels[0].wheel->lateral_velocity);
		if (car_model->physics->wheels[1].contact)
			feedback_force += car_model->physics->wheels[1].wheel->lateral_force * SIGN(car_model->physics->wheels[1].wheel->lateral_velocity);
		feedback_force *= 0.5f;
		add_force_feedback_force(car_model, feedback_force, feedback_force, 4);
	}
	max_slip = 0.0f;
	if ((float)fabs(car_model->speed) > 2.0f)
		for (wheel_loop = 0; wheel_loop < NUM_WHEELS; wheel_loop++)
			if (car_model->physics->wheels[wheel_loop].contact)
				max_slip = MAX(max_slip, car_model->physics->wheels[wheel_loop].wheel->longitudinal_slip);
	if (max_slip > 50.0f)
	{
		left_feedback_force = 0.0f;
		right_feedback_force = 0.0f;
		if (car_model->physics->wheels[0].contact)
			left_feedback_force = car_model->physics->wheels[0].wheel->delta_angle;
		if (car_model->physics->wheels[1].contact)
			right_feedback_force = -car_model->physics->wheels[1].wheel->delta_angle;
		left_feedback_force *= MAX(car_model->physics->wheels[0].wheel->longitudinal_slip, car_model->physics->wheels[2].wheel->longitudinal_slip) * 2.0f;
		right_feedback_force *= MAX(car_model->physics->wheels[1].wheel->longitudinal_slip, car_model->physics->wheels[3].wheel->longitudinal_slip) * 2.0f;
		if ((float)fabs(car->speed) > 1.0f)
			add_force_feedback_force(car_model, left_feedback_force, right_feedback_force, 5);
	}
	surface_drag = 0.0f;
	if (car_model->physics->wheels[0].contact)
		surface_drag = get_database_track_surface_info_data(car_model->physics->wheels[0].surface_type)->friction;
	if (car_model->physics->wheels[1].contact)
		surface_drag -= get_database_track_surface_info_data(car_model->physics->wheels[1].surface_type)->friction;
	surface_drag = 1.0f * speed_value * surface_drag;
	feedback_force = -surface_drag;
	if ((float)fabs(feedback_force) > 0.01f)
		add_force_feedback_force(car_model, feedback_force, feedback_force, 7);
	if (car_model->gear == 0)
	{
		value = car_model->flywheel_rpm / engine->max_rpm;
		value = (float)sin(car_model->flywheel_angle) * value;
		if ((float)fabs(value) > 0.25f)
			add_force_feedback_force(car_model, value, value, 2);
	}
	left_feedback_force = 0.0f;
	right_feedback_force = 0.0f;
	if (car_model->physics->wheels[0].contact)
	{
		left_feedback_force = (float)fabs(car_model->physics->wheels[0].wheel->extension);
		if ((float)fabs(car_model->physics->wheels[0].unknown_f0) < 0.0001f)
		{
			if (left_feedback_force < rigid_body_delta_time * 0.5f)
				left_feedback_force = 0.0f;
			left_feedback_force *= -20.0f;
		}
		else
			left_feedback_force *= -15.0f;
	}
	if (car_model->physics->wheels[1].contact)
	{
		right_feedback_force = (float)fabs(car_model->physics->wheels[1].wheel->extension);
		if ((float)fabs(car_model->physics->wheels[1].unknown_f0) < 0.0001f)
		{
			if (right_feedback_force < rigid_body_delta_time * 0.5f)
				right_feedback_force = 0.0f;
			right_feedback_force *= 20.0f;
		}
		else
			right_feedback_force *= 15.0f;
	}
	rumble = 0;
	left_surface = get_database_track_surface_info_data(car_model->physics->wheels[0].surface_type);
	surface_scale_bumps = left_surface->surface_scale_bumps;
	if (left_surface->type == TRACK_SURFACE_TYPE_KERB_OVAL)
		rumble = 1;
	right_surface = get_database_track_surface_info_data(car_model->physics->wheels[1].surface_type);
	surface_scale_bumps = MIN(right_surface->surface_scale_bumps, surface_scale_bumps);
	if (right_surface->type == TRACK_SURFACE_TYPE_KERB_OVAL)
		rumble = 1;
	if (surface_scale_bumps)
	{
		int current_vertex;
		float offset;
		float rl_offset;

		current_vertex = CAR_DATA(car_model)->current_vertex;
		offset = CAR_DATA(car_model)->offset;
		rl_offset = (float)fabs(offset / do_not_use_externd_ai_track->widths[current_vertex]);
		rl_offset *= 3.0f;
		rl_offset = CLAMP(rl_offset, 0.0f, 1.0f);
		left_feedback_force *= rl_offset;
		right_feedback_force *= rl_offset;
	}
	if (rumble)
		add_force_feedback_force(car_model, left_feedback_force, right_feedback_force, 3);
	else
		add_force_feedback_force(car_model, left_feedback_force, right_feedback_force, 8);
}

// FUNCTION: 0x5135a0
void add_force_feedback_force(CAR_MODEL *car_model, float left, float right, int type)
{
	float force;
	CAR_STATE *car;
	int controller;

	if (replay->mode == REPLAY_MODE_PLAYING)
		return;
	car = CAR_STATE_PTR(car_model->physics->index);
	controller = car->controller;
	force = (float)fabs(left) > (float)fabs(right) ? left : right;
	get_driver_profile_controller_type(controller);
	car_model->feedback_force += force;
	car_model->feedback_force = CLAMP(car_model->feedback_force, -1.0f, 1.0f);
}

// FUNCTION: 0x513660
void update_force_feedback_force(CAR_MODEL *car_model)
{
	CAR_STATE *car = CAR_STATE_PTR(car_model->physics->index);

	if (car)
	{
		int controller = car->controller;
		float result;

		if (CAR_DATA(car_model)->control_type == CONTROL_TYPE_PLAYER && get_driver_profile_controller_type(controller) == 3)
		{
			if (car_model->feedback_force < -1.0f)
				result = -1.0f;
			else
			{
				result = car_model->feedback_force > 1.0f ? 1.0f : car_model->feedback_force;
			}
			car_model->feedback_force = result;
			if (replay->mode != REPLAY_MODE_PLAYING)
			{
				double strength = get_driver_profile_force_feedback_strength(car->controller) * car_model->feedback_force;

				car_model->feedback_force = (float)strength;
				add_joystick_force(controller, (float)strength);
			}
		}
	}
	car_model->feedback_force = 0.0f;
}

// FUNCTION: 0x513750
int get_car_model_moving(CAR_MODEL *car_model)
{
	int result = 1;

	if ((float)fabs(CAR_DATA(car_model)->speed) < 5.0f && car_model->accelerator_position < 0.25f && car_model->brake_position < 0.25f)
		result = 0;
	return result;
}
