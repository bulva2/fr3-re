/* Object 522 (file name unknown): records and replays the player's controls at a fixed rate, with the positions quantised to
   bytes so that a recording plays back exactly. FR2 has this code in its model input file, where
   set_model_user_unquantized_inputs comes from. Original range 0x5144e0-0x514767. */

#include <debug.h>

#define REPLAY_MODE_PLAYING 3
#define REPLAY_SAMPLE_TIME (1.0f / 9999.0f)

/* the car model's control part: the same object as replay.c's CAR_CONTROL */
typedef struct
{
	int unknown_0[0x47];
	int state;
} INPUT_DRIVER_DATA;

typedef struct
{
	int type;
	INPUT_DRIVER_DATA *data;
} INPUT_ENTITY;

typedef struct
{
	signed char physics_id;
	char unknown_1[0xb];
	INPUT_ENTITY *entity;
} INPUT_PHYSICS_DATA;

typedef struct
{
	INPUT_PHYSICS_DATA *physics_data;
	int flags;
	char unknown_8[5];
	unsigned char accelerator;
	unsigned char brake;
	char unknown_f[4];
	signed char steering;
	char unknown_14[0x14];
	float separate_accelerator_position;
	float separate_brake_position;
	float accelerator_position;
	float brake_position;
	char unknown_38[0xc];
	float steering_position;
} CAR_MODEL_INPUT;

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

extern REPLAY *replay;
extern float rigid_body_delta_time;
extern float time_acceleration;
extern void record_model_user_inputs(CAR_MODEL_INPUT *car_model);
extern void replay_model_user_inputs(CAR_MODEL_INPUT *car_model);

void set_model_user_unquantized_inputs(CAR_MODEL_INPUT *car_model, int set_separates);

// FUNCTION: 0x5144e0
void record_quantized_model_user_inputs(CAR_MODEL_INPUT *car_model)
{
	int physics_id = car_model->physics_data->physics_id;

	suppress_debug_log_timing_info(1);
	if (replay->players[physics_id].time <= 0.0f)
	{
		replay->players[physics_id].time = REPLAY_SAMPLE_TIME;
		if (replay->mode != REPLAY_MODE_PLAYING)
		{
			if (car_model->physics_data->entity->data->state != 1 && car_model->physics_data->entity->data->state != 2)
			{
				float accelerator_position = car_model->accelerator_position;
				float brake_position;
				float steering_position;

				accelerator_position *= 255.0f;
				car_model->accelerator = (int)(accelerator_position + 0.5f);
				brake_position = car_model->brake_position;
				brake_position *= 255.0f;
				car_model->brake = (int)(brake_position + 0.5f);
				steering_position = car_model->steering_position;
				steering_position *= 127.0f;
				car_model->steering = (int)(steering_position + (car_model->steering_position >= 0.0f ? 1.0f : -1.0f) * 0.5f);
				record_model_user_inputs(car_model);
				set_model_user_unquantized_inputs(car_model, 0);
			}
		}
	}
	replay->players[physics_id].time -= rigid_body_delta_time;
	suppress_debug_log_timing_info(0);
}

// FUNCTION: 0x514630
void playback_quantized_model_user_inputs(CAR_MODEL_INPUT *car_model)
{
	int physics_id = car_model->physics_data->physics_id;

	suppress_debug_log_timing_info(1);
	if (replay->players[physics_id].time <= 0.0f)
	{
		replay->players[physics_id].time = REPLAY_SAMPLE_TIME;
		if (replay->mode == REPLAY_MODE_PLAYING && car_model->physics_data->entity->data->state != 1
			&& car_model->physics_data->entity->data->state != 2)
		{
			replay_model_user_inputs(car_model);
			set_model_user_unquantized_inputs(car_model, 1);
		}
		else
			replay->players[physics_id].flags = car_model->flags;
	}
	replay->players[physics_id].time -= rigid_body_delta_time * time_acceleration;
	suppress_debug_log_timing_info(0);
}

// FUNCTION: 0x514700
void set_model_user_unquantized_inputs(CAR_MODEL_INPUT *car_model, int set_separates)
{
	float signed_resolution = 127.0f;
	float unsigned_resolution = 1.0f / 255.0f;
	short accelerator = car_model->accelerator;
	short brake = car_model->brake;
	short steering = car_model->steering;
	float accelerator_position = accelerator * unsigned_resolution;
	float brake_position = brake * unsigned_resolution;

	car_model->steering_position = steering / signed_resolution;
	if (set_separates)
	{
		car_model->separate_accelerator_position = accelerator_position;
		car_model->separate_brake_position = brake_position;
	}
	else
	{
		car_model->accelerator_position = accelerator_position;
		car_model->brake_position = brake_position;
	}
}
