/* Object 521 (file name unknown): writes the car model's state to a file, compares a later run with it and lists both when they
   differ. Names from FR2, member names from the messages. Original range 0x513790-0x5144d9. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <files.h>
#include <safestr.h>

typedef struct
{
	signed char index;
	char unknown_1[7];
	char *name;
	ENTITY *entity;
} MODEL_PHYSICS;

typedef struct
{
	int unknown_0;
	int unknown_4;
	int unknown_8;
	int unknown_c;
} MODEL_UNKNOWN;

typedef struct
{
	MODEL_PHYSICS *physics;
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
	int digital_accelerator_max;
	int digital_brake_max;
	int combined_accelerator_brake_position;
	int digital_accelerator_position;
	int digital_brake_position;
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
	int unknown_50;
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
	int unknown_7c[2];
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
	float brake_force[4];
	float wheel_heading;
	float wheel_resistance;
	float wheel_torque[4];
	float speed;
	float slip_streaming_effect;
	float drag_vector[4];
	unsigned char ignition;
	float feedback_force;
	void *object_fader;
	struct
	{
		unsigned char flags : 4;
	} unknown_108;
	MODEL_UNKNOWN unknown_10c[4];
	float performance_tuning_values[3];
	int unknown_158[2];
} CAR_MODEL;

extern float rigid_body_delta_time;
extern float get_game_loop_time(void);
extern char *get_gameflow_track_name(void);
extern int get_rigid_body_frame_count(void);

static char model_buffer_offset[32];
int model_buffer_index = 0;

void set_model_buffer_offset(void *base, void *member);
void set_ignore_model_variables(CAR_MODEL *car_model);

// FUNCTION: 0x513790
void model_debug_dump_data(CAR_MODEL *car_model, char *filename)
{
	int loop;
	int wheel_loop;

	log_printf(filename, "Dumping Model %d, game_time %f, rb_delta_time %f", car_model, get_game_loop_time(), rigid_body_delta_time);
	log_printf(filename, "Frame %d : Dumping MODEL %d [%s : car %s], game_time %.20f, rb_delta_time %.20f", get_rigid_body_frame_count(), car_model,
		car_model->physics ? car_model->physics->name : "No Physics",
		car_model->physics && car_model->physics->entity ? entity_type_database[car_model->physics->entity->type].name : "NONE", get_game_loop_time(),
		rigid_body_delta_time);
	log_printf(filename, "Track %s, No_of_cars %d, No_of_players %d, position %d", get_gameflow_track_name(), get_entity_list_size(get_session_entity(), LIST_TYPE_SESSION_CAR),
		((SESSION_ENTITY *)get_session_entity()->data)->number_of_players,
		car_model->physics && car_model->physics->entity ? ((CAR_ENTITY *)car_model->physics->entity->data)->position : 0);
	model_buffer_index = 0;
	set_model_buffer_offset(car_model, &car_model->physics);
	log_printf(filename, "%s\tphysics : %08x - IGNORED", model_buffer_offset, car_model->physics);
	set_model_buffer_offset(car_model, &car_model->inputs);
	log_printf(filename, "%s\tinputs : %d - IGNORED", model_buffer_offset, car_model->inputs);
	set_model_buffer_offset(car_model, &car_model->simulation_mode);
	log_printf(filename, "%s\tsimulation_mode : %#08x", model_buffer_offset, car_model->simulation_mode);
	set_model_buffer_offset(car_model, &car_model->accelerator_and_brake_reversed);
	log_printf(filename, "%s\taccelerator_and_brake_reversed : %#08x", model_buffer_offset, car_model->accelerator_and_brake_reversed);
	set_model_buffer_offset(car_model, &car_model->quantized_accelerator_position);
	log_printf(filename, "%s\tquantized_accelerator_position : %#08x", model_buffer_offset, *(int *)&car_model->quantized_accelerator_position);
	set_model_buffer_offset(car_model, &car_model->quantized_brake_position);
	log_printf(filename, "%s\tquantized_brake_position : %#08x", model_buffer_offset, *(int *)&car_model->quantized_brake_position);
	set_model_buffer_offset(car_model, &car_model->quantized_hand_brake_position);
	log_printf(filename, "%s\tquantized_hand_brake_position : %#08x", model_buffer_offset, *(int *)&car_model->quantized_hand_brake_position);
	set_model_buffer_offset(car_model, &car_model->quantized_clutch_position);
	log_printf(filename, "%s\tquantized_clutch_position : %#08x", model_buffer_offset, *(int *)&car_model->quantized_clutch_position);
	set_model_buffer_offset(car_model, &car_model->gear);
	log_printf(filename, "%s\tgear : %d", model_buffer_offset, car_model->gear);
	set_model_buffer_offset(car_model, &car_model->clutch_disabled);
	log_printf(filename, "%s\tclutch_disabled : %d", model_buffer_offset, car_model->clutch_disabled);
	set_model_buffer_offset(car_model, &car_model->quantized_steering_position);
	log_printf(filename, "%s\tquantized_steering_position : %#08x", model_buffer_offset, *(int *)&car_model->quantized_steering_position);
	set_model_buffer_offset(car_model, &car_model->digital_accelerator_max);
	log_printf(filename, "%s\tdigital_accelerator_max : %#08x - IGNORED", model_buffer_offset, car_model->digital_accelerator_max);
	set_model_buffer_offset(car_model, &car_model->digital_brake_max);
	log_printf(filename, "%s\tdigital_brake_max : %#08x - IGNORED", model_buffer_offset, car_model->digital_brake_max);
	set_model_buffer_offset(car_model, &car_model->combined_accelerator_brake_position);
	log_printf(filename, "%s\tcombined_accelerator_brake_position : %#08x - IGNORED", model_buffer_offset, car_model->combined_accelerator_brake_position);
	set_model_buffer_offset(car_model, &car_model->digital_accelerator_position);
	log_printf(filename, "%s\tdigital_accelerator_position : %#08x - IGNORED", model_buffer_offset, car_model->digital_accelerator_position);
	set_model_buffer_offset(car_model, &car_model->digital_brake_position);
	log_printf(filename, "%s\tdigital_brake_position : %#08x - IGNORED", model_buffer_offset, car_model->digital_brake_position);
	set_model_buffer_offset(car_model, &car_model->seperate_accelerator_position);
	log_printf(filename, "%s\tseperate_accelerator_position : %#08x - IGNORED", model_buffer_offset, *(int *)&car_model->seperate_accelerator_position);
	set_model_buffer_offset(car_model, &car_model->seperate_brake_position);
	log_printf(filename, "%s\tseperate_brake_position : %#08x - IGNORED", model_buffer_offset, *(int *)&car_model->seperate_brake_position);
	set_model_buffer_offset(car_model, &car_model->accelerator_position);
	log_printf(filename, "%s\taccelerator_position : %#08x (%f)", model_buffer_offset, *(int *)&car_model->accelerator_position, car_model->accelerator_position);
	set_model_buffer_offset(car_model, &car_model->brake_position);
	log_printf(filename, "%s\tbrake_position : %#08x (%f)", model_buffer_offset, *(int *)&car_model->brake_position, car_model->brake_position);
	set_model_buffer_offset(car_model, &car_model->hand_brake_position);
	log_printf(filename, "%s\thand_brake_position : %#08x (%f)", model_buffer_offset, *(int *)&car_model->hand_brake_position, car_model->hand_brake_position);
	set_model_buffer_offset(car_model, &car_model->clutch_position);
	log_printf(filename, "%s\tclutch_position : %#08x (%f)", model_buffer_offset, *(int *)&car_model->clutch_position, car_model->clutch_position);
	set_model_buffer_offset(car_model, &car_model->raw_steering_position);
	log_printf(filename, "%s\traw_steering_position : %#08x - IGNORED", model_buffer_offset, *(int *)&car_model->raw_steering_position);
	set_model_buffer_offset(car_model, &car_model->steering_position);
	log_printf(filename, "%s\tsteering_position : %#08x (%f)", model_buffer_offset, *(int *)&car_model->steering_position, car_model->steering_position);
	set_model_buffer_offset(car_model, &car_model->steering_return);
	log_printf(filename, "%s\tsteering_return : %#08x", model_buffer_offset, *(int *)&car_model->steering_return);
	set_model_buffer_offset(car_model, &car_model->steering_max);
	log_printf(filename, "%s\tsteering_max : %#08x", model_buffer_offset, *(int *)&car_model->steering_max);
	set_model_buffer_offset(car_model, &car_model->reset_timer);
	log_printf(filename, "%s\treset_timer : %#08x", model_buffer_offset, *(int *)&car_model->reset_timer);
	set_model_buffer_offset(car_model, &car_model->turbo_rpm);
	log_printf(filename, "%s\tturbo_rpm : %#08x", model_buffer_offset, *(int *)&car_model->turbo_rpm);
	set_model_buffer_offset(car_model, &car_model->delta_turbo_pressure);
	log_printf(filename, "%s\tdelta_turbo_pressure : %#08x", model_buffer_offset, *(int *)&car_model->delta_turbo_pressure);
	set_model_buffer_offset(car_model, &car_model->turbo_pressure);
	log_printf(filename, "%s\tturbo_pressure : %#08x", model_buffer_offset, *(int *)&car_model->turbo_pressure);
	set_model_buffer_offset(car_model, &car_model->fuel_pipe);
	log_printf(filename, "%s\tfuel_pipe : %#08x", model_buffer_offset, *(int *)&car_model->fuel_pipe);
	set_model_buffer_offset(car_model, &car_model->fuel_flow);
	log_printf(filename, "%s\tfuel_flow : %#08x", model_buffer_offset, *(int *)&car_model->fuel_flow);
	set_model_buffer_offset(car_model, &car_model->air_flow);
	log_printf(filename, "%s\tair_flow : %#08x", model_buffer_offset, *(int *)&car_model->air_flow);
	set_model_buffer_offset(car_model, &car_model->mixture);
	log_printf(filename, "%s\tmixture : %#08x", model_buffer_offset, *(int *)&car_model->mixture);
	set_model_buffer_offset(car_model, &car_model->nitro);
	log_printf(filename, "%s\tnitro : %#08x", model_buffer_offset, *(int *)&car_model->nitro);
	set_model_buffer_offset(car_model, &car_model->multiplayer_catchup);
	log_printf(filename, "%s\tmultiplayer_catchup : %#08x", model_buffer_offset, *(int *)&car_model->multiplayer_catchup);
	set_model_buffer_offset(car_model, &car_model->last_flywheel_rpm);
	log_printf(filename, "%s\tlast_flywheel_rpm : %#08x", model_buffer_offset, *(int *)&car_model->last_flywheel_rpm);
	set_model_buffer_offset(car_model, &car_model->flywheel_power);
	log_printf(filename, "%s\tflywheel_power : %#08x", model_buffer_offset, *(int *)&car_model->flywheel_power);
	set_model_buffer_offset(car_model, &car_model->flywheel_rpm);
	log_printf(filename, "%s\tflywheel_rpm : %#08x", model_buffer_offset, *(int *)&car_model->flywheel_rpm);
	set_model_buffer_offset(car_model, &car_model->flywheel_angle);
	log_printf(filename, "%s\tflywheel_angle : %#08x", model_buffer_offset, *(int *)&car_model->flywheel_angle);
	set_model_buffer_offset(car_model, &car_model->engine_load);
	log_printf(filename, "%s\tengine_load : %#08x", model_buffer_offset, *(int *)&car_model->engine_load);
	set_model_buffer_offset(car_model, &car_model->clutch_resistance);
	log_printf(filename, "%s\tclutch_resistance : %#08x", model_buffer_offset, *(int *)&car_model->clutch_resistance);
	set_model_buffer_offset(car_model, &car_model->clutch_power);
	log_printf(filename, "%s\tclutch_power : %#08x", model_buffer_offset, *(int *)&car_model->clutch_power);
	set_model_buffer_offset(car_model, &car_model->clutch_rpm);
	log_printf(filename, "%s\tclutch_rpm : %#08x", model_buffer_offset, *(int *)&car_model->clutch_rpm);
	set_model_buffer_offset(car_model, &car_model->gearbox_resistance);
	log_printf(filename, "%s\tgearbox_resistance : %#08x", model_buffer_offset, *(int *)&car_model->gearbox_resistance);
	set_model_buffer_offset(car_model, &car_model->gearbox_power);
	log_printf(filename, "%s\tgearbox_power : %#08x", model_buffer_offset, *(int *)&car_model->gearbox_power);
	set_model_buffer_offset(car_model, &car_model->gearbox_rpm);
	log_printf(filename, "%s\tgearbox_rpm : %#08x", model_buffer_offset, *(int *)&car_model->gearbox_rpm);
	set_model_buffer_offset(car_model, &car_model->gearbox_current_gearing);
	log_printf(filename, "%s\tgearbox_current_gearing : %#08x", model_buffer_offset, *(int *)&car_model->gearbox_current_gearing);
	set_model_buffer_offset(car_model, &car_model->gear_change_timer);
	log_printf(filename, "%s\tgear_change_timer : %#08x - IGNORED", model_buffer_offset, *(int *)&car_model->gear_change_timer);
	set_model_buffer_offset(car_model, &car_model->brake_resistance);
	log_printf(filename, "%s\tbrake_resistance : %#08x", model_buffer_offset, *(int *)&car_model->brake_resistance);
	for (wheel_loop = 0; wheel_loop < 4; wheel_loop++)
	{
		set_model_buffer_offset(car_model, &car_model->brake_force[wheel_loop]);
		log_printf(filename, "%s\tbrake_force [%d] : %#08x", model_buffer_offset, wheel_loop, *(int *)&car_model->brake_force[wheel_loop]);
	}
	set_model_buffer_offset(car_model, &car_model->wheel_heading);
	log_printf(filename, "%s\twheel_heading : %#08x", model_buffer_offset, *(int *)&car_model->wheel_heading);
	set_model_buffer_offset(car_model, &car_model->wheel_resistance);
	log_printf(filename, "%s\twheel_resistance : %#08x", model_buffer_offset, *(int *)&car_model->wheel_resistance);
	for (wheel_loop = 0; wheel_loop < 4; wheel_loop++)
	{
		set_model_buffer_offset(car_model, &car_model->wheel_torque[wheel_loop]);
		log_printf(filename, "%s\twheel_torque [%d] : %#08x", model_buffer_offset, wheel_loop, *(int *)&car_model->wheel_torque[wheel_loop]);
	}
	set_model_buffer_offset(car_model, &car_model->speed);
	log_printf(filename, "%s\tspeed : %#08x", model_buffer_offset, *(int *)&car_model->speed);
	set_model_buffer_offset(car_model, &car_model->slip_streaming_effect);
	log_printf(filename, "%s\tslip_streaming_effect : %#08x", model_buffer_offset, *(int *)&car_model->slip_streaming_effect);
	set_model_buffer_offset(car_model, &car_model->drag_vector);
	log_printf(filename, "%s\tdrag_vector : [%#08x, %#08x, %#08x, %#08x]", model_buffer_offset, *(int *)&car_model->drag_vector[0], *(int *)&car_model->drag_vector[1], *(int *)&car_model->drag_vector[2], *(int *)&car_model->drag_vector[3]);
	set_model_buffer_offset(car_model, &car_model->ignition);
	log_printf(filename, "%s\tignition : %d", model_buffer_offset, car_model->ignition);
	set_model_buffer_offset(car_model, &car_model->feedback_force);
	log_printf(filename, "%s\tfeedback_force : %#08x - IGNORED", model_buffer_offset, *(int *)&car_model->feedback_force);
	set_model_buffer_offset(car_model, &car_model->object_fader);
	log_printf(filename, "%s\tobject_fader : %08x - IGNORED", model_buffer_offset, car_model->object_fader);
	for (loop = 0; loop < 3; loop++)
	{
		set_model_buffer_offset(car_model, &car_model->performance_tuning_values[loop]);
		log_printf(filename, "%s\tperformance_tuning_values [%d] : %#08x (%f)", model_buffer_offset, loop, *(int *)&car_model->performance_tuning_values[loop], car_model->performance_tuning_values[loop]);
	}
}

// FUNCTION: 0x5141c0
void set_model_buffer_offset(void *base, void *member)
{
	safe_sprintf(model_buffer_offset, sizeof(model_buffer_offset), "%d:%#08x", model_buffer_index, (char *)member - (char *)base);
}

// FUNCTION: 0x5141e0
int model_debug_dump_structure(CAR_MODEL *car_model, int count)
{
	CAR_MODEL temp_car_model;
	char filename[64];
	FILE *file_ptr;

	safe_sprintf(filename, sizeof(filename), "physics\\cm%d%d.dmp", car_model->physics->index, count);
	file_ptr = safe_fopen(filename, "wb");
	memcpy(&temp_car_model, car_model, sizeof(CAR_MODEL));
	set_ignore_model_variables(&temp_car_model);
	safe_fwrite(&temp_car_model, sizeof(CAR_MODEL), 1, file_ptr);
	safe_fclose(file_ptr);
	return count;
}

// FUNCTION: 0x514270
int model_debug_compare_structure_dump_to_car_model(int index, int count, CAR_MODEL *car_model)
{
	CAR_MODEL car_model1;
	CAR_MODEL car_model2;
	char *ptr1;
	char *ptr2;
	FILE *file_ptr;
	char filename[64];
	int flag = 1;
	unsigned int compare_loop;

	memset(&car_model1, 0, sizeof(CAR_MODEL));
	memset(&car_model2, 0, sizeof(CAR_MODEL));
	safe_sprintf(filename, sizeof(filename), "physics\\cm%d%d.dmp", index, count);
	file_ptr = safe_fopen(filename, "rb");
	if (!file_ptr)
		return 1;
	safe_fread(&car_model1, sizeof(CAR_MODEL), 1, file_ptr);
	safe_fclose(file_ptr);
	memcpy(&car_model2, car_model, sizeof(CAR_MODEL));
	set_ignore_model_variables(&car_model2);
	ptr1 = (char *)&car_model1;
	ptr2 = (char *)&car_model2;
	for (compare_loop = 0; compare_loop < sizeof(CAR_MODEL); compare_loop++)
	{
		if (*ptr1 != *ptr2)
			flag = 0;
		ptr1++;
		ptr2++;
	}
	if (!flag)
	{
		safe_sprintf(filename, sizeof(filename), "physics\\cm%d1.map", index);
		reset_log_file(filename);
		model_debug_dump_data(&car_model1, filename);
		safe_sprintf(filename, sizeof(filename), "physics\\cm%d2.map", index);
		reset_log_file(filename);
		model_debug_dump_data(&car_model2, filename);
	}
	return flag;
}

// FUNCTION: 0x5143c0
void set_ignore_model_variables(CAR_MODEL *car_model)
{
	car_model->inputs = 1;
	car_model->physics = 0;
	car_model->object_fader = 0;
	car_model->digital_accelerator_position = 0;
	car_model->digital_brake_position = 0;
	car_model->combined_accelerator_brake_position = 0;
	car_model->seperate_accelerator_position = 0;
	car_model->seperate_brake_position = 0;
	car_model->digital_accelerator_max = 0;
	car_model->digital_brake_max = 0;
	car_model->raw_steering_position = 0;
	car_model->gear_change_timer = 0;
	car_model->feedback_force = 0;
	car_model->accelerator_and_brake_reversed = 0;
	car_model->unknown_10c[0].unknown_0 = 0;
	car_model->unknown_10c[0].unknown_8 = 0;
	car_model->unknown_10c[0].unknown_4 = 0;
	car_model->unknown_10c[0].unknown_c = 0;
	car_model->unknown_10c[1].unknown_0 = 0;
	car_model->unknown_10c[1].unknown_8 = 0;
	car_model->unknown_10c[1].unknown_4 = 0;
	car_model->unknown_10c[1].unknown_c = 0;
	car_model->unknown_10c[2].unknown_0 = 0;
	car_model->unknown_10c[2].unknown_8 = 0;
	car_model->unknown_10c[2].unknown_4 = 0;
	car_model->unknown_10c[2].unknown_c = 0;
	car_model->unknown_10c[3].unknown_0 = 0;
	car_model->unknown_10c[3].unknown_8 = 0;
	car_model->unknown_10c[3].unknown_4 = 0;
	car_model->unknown_10c[3].unknown_c = 0;
	car_model->unknown_108.flags = 0;
}
