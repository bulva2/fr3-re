/* The car model (\fr3\source\model\model.c): what a car's engine, gearbox, brakes, steering and tyres do. The member names of CAR_MODEL are
   the original's, from the text modeldbg.c prints. */
#ifndef MODEL_H
#define MODEL_H

#include <vector.h>
#include <entity.h>
#include <linklist.h>
#include <physics.h>

struct REPLAY_CAR_DATA_STRUCT;

/* a trick: how far or how long it went on, the player's best, the last one and the time it's still shown */
typedef struct
{
	float current;
	float best;
	float last;
	float timer;
} CAR_TRICK;

typedef struct CAR_MODEL_STRUCT
{
	RIGID_BODY *physics;
	int inputs;								/* MODEL_INPUT_TYPES bits, see replay.h */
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
	float braking_force[NUMBER_OF_WHEELS];
	float wheel_heading;
	float wheel_resistance;
	float wheel_torque[NUMBER_OF_WHEELS];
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
	unsigned char show_air : 1;
	unsigned char show_drift : 1;
	unsigned char show_unused_trick : 1;
	unsigned char show_wheel_spin : 1;
	CAR_TRICK drift;
	CAR_TRICK wheel_spin;
	CAR_TRICK air;
	CAR_TRICK unused_trick;
	float performance_tuning_values[3];
	float average_speed;
	int average_speed_count;
} CAR_MODEL;

extern void initialise_car_model_system(void);
extern void deinitialise_car_model_system(void);
extern void initialise_car_model(CAR_MODEL *car_model, float total_interpolant, float offset, VECTOR *direction, VECTOR *motion_vector);
extern void integrate_car_model(CAR_MODEL *car_model, VECTOR *position, VECTOR *velocity, VECTOR *acceleration, VECTOR *angular_momentum, VIEWPOINT *attitude, float time);
extern void reset_car_model_values(CAR_MODEL *car_model);
extern void set_car_model_position(CAR_MODEL *car_model, VECTOR *position, int above_ground, float height);
extern void set_car_model_attitude(CAR_MODEL *car_model, VIEWPOINT *attitude, VECTOR *angular_momentum, int on_ground);
extern void set_car_model_velocity(CAR_MODEL *car_model, VECTOR *motion_vector);
extern void model_initialise_car_from_database(CAR_MODEL *car_model);
extern void model_initialise_suspension_from_database(CAR_MODEL *car_model);
extern void clear_car_model_inputs(CAR_MODEL *car_model);
extern CAR_MODEL *create_car_model(ENTITY *en, RIGID_BODY *physics);
extern void destroy_car_model(void *data);
extern void destroy_all_car_models(void);
extern void update_car_model(int iteration);
extern void model_update_safety_checks(CAR_MODEL *car_model);
extern void update_super_start(CAR_MODEL *car_model);
extern void model_input_system(CAR_MODEL *car_model, struct REPLAY_CAR_DATA_STRUCT *inputs, float *accelerator, float *clutch, signed char *gear, float *brake, float *hand_brake, float *steering);
extern void model_ignition_system(float fuel_mass, float *flywheel_rpm, float *accelerator, unsigned char *ignition);
extern void model_aspiration_system(CAR_MODEL *car_model, float flywheel_rpm, float *air_flow, float *turbo_rpm, float *turbo_pressure, float engine_load);
extern void model_fueling_system(CAR_MODEL *car_model, float accelerator, float flywheel_rpm, float air_flow, int current_gear, float clutch_position, float *fuel_mass, float *fuel_flow, float *fuel_pipe, float *mixture, VECTOR *position, VECTOR *velocity);
extern void model_engine_system(CAR_MODEL *car_model, struct DATABASE_ENGINE_STRUCT *engine, float mixture, float clutch_resistance, float *flywheel_power, float *flywheel_rpm);
extern void model_clutch_system(CAR_MODEL *car_model, float clutch, float *flywheel_power, float *flywheel_rpm, float gearbox_resistance, float *clutch_power, float *clutch_rpm, float *clutch_resistance);
extern void model_gearbox_system(CAR_MODEL *car_model, float *clutch_power, float *clutch_rpm, int gear, float brake_resistance, float wheel_resistance, float *gearbox_power, float *gearbox_rpm, float *gearbox_resistance);
extern void model_suspension_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
extern void model_anti_roll_and_dive_system(CAR_MODEL *car_model);
extern void model_steering_input_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
extern void model_steering_system(CAR_MODEL *car_model, float steering, float *wheel_heading);
extern void model_limited_slip_differential(CAR_MODEL *car_model, float *gearbox_power, float *wheel_torque);
extern void model_brake_system(CAR_MODEL *car_model, float brake, float hand_brake, float *braking_force, float *brake_resistance);
extern void model_tyre_contact_patch(CAR_MODEL *car_model);
extern void model_tyre_system(CAR_MODEL *car_model, float *wheel_torque, float *gearbox_rpm, float *braking_force, float *wheel_resistance);
extern void model_wheel_skid_status(CAR_MODEL *car_model);
extern void model_traction_system(CAR_MODEL *car_model);
extern float model_aerodynamics_system(int iteration, CAR_MODEL *car_model, VECTOR *velocity, int apply_forces_flag);
extern int car_model_automatic_gearbox(CAR_MODEL *car_model, int model_inputs, float this_rpm, int current_gear);
extern void move_steering_towards(CAR_MODEL *car_model, float target, float *heading, float *delta, float speed, float car_speed, float time);
extern float get_model_engine_power(struct DATABASE_ENGINE_STRUCT *engine, float rpm);
extern int get_car_controller_type(ENTITY *en);
extern float get_car_model_throttle_position_for_given_acceleration(CAR_MODEL *car_model, float acceleration);
extern float get_car_model_camera_shake_additional_height(CAR_MODEL *car_model);
extern void model_calculate_wheel_spacing(CAR_MODEL *car_model);
extern float model_calculate_steady_state_load(CAR_MODEL *car_model);
extern float model_calculate_slope_load(CAR_MODEL *car_model);
extern float model_calculate_delta_rpm_load(CAR_MODEL *car_model);
extern void update_car_model_grip(CAR_MODEL *car_model);
extern void update_multiplayer_catchup(void);
extern float get_model_delta_time(void);
extern void set_model_delta_time(float time);
extern LINKED_LIST *get_car_model_list(void);
extern int get_car_model_drive_type(CAR_MODEL *car_model);
extern int check_powered_wheels_have_traction(CAR_MODEL *car_model);
extern void set_car_model_performance_tuning_value(CAR_MODEL *car_model, int type, float value);
extern float get_car_model_performance_tuning_value(CAR_MODEL *car_model, int type);
extern void set_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type, int flag);
extern int get_car_model_gameplay_modification_flag(CAR_MODEL *car_model, int type);
extern void set_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type, int flag);
extern int get_car_model_gameplay_modification_override(CAR_MODEL *car_model, int type);
extern float get_car_wheel_longitudinal_slip_value(CAR_MODEL *car_model, int wheel);
extern float get_car_wheel_lateral_slip_value(CAR_MODEL *car_model, int wheel);
extern float get_model_max_wheel_angle(struct DATABASE_CONTROL_STRUCT *control, float speed);
extern float get_model_max_steering_angle(struct DATABASE_CONTROL_STRUCT *control, float speed);
extern float get_model_max_steering_speed(struct DATABASE_CONTROL_STRUCT *control, float speed);
extern float get_model_dpad_steering_input(struct DATABASE_CONTROL_STRUCT *control, float input);
extern float get_model_joypad_steering_input(struct DATABASE_CONTROL_STRUCT *control, float input);
extern void set_car_model_simulation_mode(CAR_MODEL *car_model, int mode);
extern int get_car_model_simulation_mode(CAR_MODEL *car_model);
extern int get_car_model_automatic_gearbox_enabled(CAR_MODEL *car_model);
extern int get_car_model_traction_control_enabled(CAR_MODEL *car_model);
extern int get_car_model_anti_lock_brakes_enabled(CAR_MODEL *car_model);
extern void fade_out_car_model(int *index);
extern void reset_car_model_event(void *data);
extern void reset_car_model(CAR_MODEL *car_model, float total_interpolant, float offset);
extern void stop_car_model(CAR_MODEL *car_model);
extern int set_body_mounting_angle(struct DATABASE_BODY_STRUCT *body, int type, float angle);
extern int get_body_mounting_angle(struct DATABASE_BODY_STRUCT *body, int type, float *angle);
extern void output_model_values_to_entity(CAR_MODEL *car_model);
extern void start_car_model_super_start(CAR_MODEL *car_model, int type);
extern void model_update_force_feedback(CAR_MODEL *car_model);
extern void add_force_feedback_force(CAR_MODEL *car_model, float left, float right, int type);
extern void update_force_feedback_force(CAR_MODEL *car_model);
extern int get_car_model_moving(CAR_MODEL *car_model);

#endif
