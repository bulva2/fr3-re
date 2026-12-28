/* Object 522 (file name unknown): records and replays the player's controls at a fixed rate, with the positions quantised to
   bytes so that a recording plays back exactly. FR2 has this code in its model input file, where
   set_model_user_unquantized_inputs comes from. Original range 0x5144e0-0x514767. */

#include <debug.h>
#include <replay.h>
#include <model.h>
#include <ent_data.h>

#define REPLAY_SAMPLE_TIME (1.0f / 9999.0f)

extern float rigid_body_delta_time;
extern float time_acceleration;
extern void record_model_user_inputs(CAR_MODEL *car_model);
extern void replay_model_user_inputs(CAR_MODEL *car_model);

void set_model_user_unquantized_inputs(CAR_MODEL *car_model, int set_separates);

// FUNCTION: 0x5144e0
void record_quantized_model_user_inputs(CAR_MODEL *car_model)
{
	int physics_id = car_model->physics->id;

	suppress_debug_log_timing_info(1);
	if (replay->car_data[physics_id].timer <= 0.0f)
	{
		replay->car_data[physics_id].timer = REPLAY_SAMPLE_TIME;
		if (replay->replay_mode != REPLAY_REPLAYING)
		{
			if (((CAR_ENTITY *)car_model->physics->en->data)->control_type != 1 && ((CAR_ENTITY *)car_model->physics->en->data)->control_type != 2)
			{
				float accelerator_position = car_model->accelerator_position;
				float brake_position;
				float steering_position;

				accelerator_position *= 255.0f;
				car_model->quantized_accelerator_position = (int)(accelerator_position + 0.5f);
				brake_position = car_model->brake_position;
				brake_position *= 255.0f;
				car_model->quantized_brake_position = (int)(brake_position + 0.5f);
				steering_position = car_model->steering_position;
				steering_position *= 127.0f;
				car_model->quantized_steering_position = (int)(steering_position + (car_model->steering_position >= 0.0f ? 1.0f : -1.0f) * 0.5f);
				record_model_user_inputs(car_model);
				set_model_user_unquantized_inputs(car_model, 0);
			}
		}
	}
	replay->car_data[physics_id].timer -= rigid_body_delta_time;
	suppress_debug_log_timing_info(0);
}

// FUNCTION: 0x514630
void playback_quantized_model_user_inputs(CAR_MODEL *car_model)
{
	int physics_id = car_model->physics->id;

	suppress_debug_log_timing_info(1);
	if (replay->car_data[physics_id].timer <= 0.0f)
	{
		replay->car_data[physics_id].timer = REPLAY_SAMPLE_TIME;
		if (replay->replay_mode == REPLAY_REPLAYING && ((CAR_ENTITY *)car_model->physics->en->data)->control_type != 1
			&& ((CAR_ENTITY *)car_model->physics->en->data)->control_type != 2)
		{
			replay_model_user_inputs(car_model);
			set_model_user_unquantized_inputs(car_model, 1);
		}
		else
			replay->car_data[physics_id].replay_inputs = car_model->inputs;
	}
	replay->car_data[physics_id].timer -= rigid_body_delta_time * time_acceleration;
	suppress_debug_log_timing_info(0);
}

// FUNCTION: 0x514700
void set_model_user_unquantized_inputs(CAR_MODEL *car_model, int set_separates)
{
	float signed_resolution = 127.0f;
	float unsigned_resolution = 1.0f / 255.0f;
	short accelerator = car_model->quantized_accelerator_position;
	short brake = car_model->quantized_brake_position;
	short steering = car_model->quantized_steering_position;
	float accelerator_position = accelerator * unsigned_resolution;
	float brake_position = brake * unsigned_resolution;

	car_model->steering_position = steering / signed_resolution;
	if (set_separates)
	{
		car_model->seperate_accelerator_position = accelerator_position;
		car_model->seperate_brake_position = brake_position;
	}
	else
	{
		car_model->accelerator_position = accelerator_position;
		car_model->brake_position = brake_position;
	}
}
