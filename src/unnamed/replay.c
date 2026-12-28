/* The replay system: one big buffer, allocated once, holding a recording of both players' cars and the frame rate
   index of every frame, plus the state machine that records and plays it back. Links immediately before backrend.c,
   so it belongs to \fr3\source\backrend\; the original file name is unknown (the logs it resets are
   logfile\replay.log, logfile\replay.out and logfile\replay.in). The structs are FR2's (replay.h); function names are ours. Original range 0x524280-0x5258ff. */

#include <string.h>
#include <debug.h>
#include <gamepool.h>
#include <safemem.h>
#include <ev_push.h>
#include <control.h>
#include <dinput.h>
#include <pack.h>
#include <vector.h>
#include <entity.h>
#include <ent_data.h>
#include <gf_extrn.h>
#include <matrix.h>
#include <replay.h>
#include <model.h>

#define REPLAY_POOL 0x3f
#define REPLAY_PLAYERS 2	/* the session's player cars */
extern int get_gameflow_number_of_players(void);
extern int get_driver_profile_controller_type(int index);
extern void replay_recording_started_stub(PACK_DATA *pack);
extern void replay_playback_started_stub(PACK_DATA *pack);
extern void change_camera_event(void);
extern void activate_next_session_director(void);
extern int calculate_fixed_frame_rate_index(float seconds);
extern void set_fixed_frame_rate_index(int index);
extern void set_game_delta_time(float delta_time);
extern void set_rigid_body_delta_time(float delta_time);
extern float game_delta_time;

typedef struct FIXED_FRAME_RATE	/* as in timeaccl.c */
{
	int iterations;
	float frame_rate;
	float delta_time;
	float iteration_delta_time;
} FIXED_FRAME_RATE;

extern FIXED_FRAME_RATE fixed_frame_rates[];

REPLAY *replay = 0;
int replay_frame_index = 0;
int replay_frame_count;

// FUNCTION: 0x524280
void initialise_replay_system(void)
{
	int i;

	reset_log_file("logfile\\replay.log");
	reset_log_file("logfile\\replay.out");
	reset_log_file("logfile\\replay.in");
	replay = safe_malloc_aligned_memory(get_game_memory_pool(REPLAY_POOL), sizeof(REPLAY), 0);
	memset(replay, 0, sizeof(REPLAY));
	set_replay_frame_index(0);
	replay->file_size = 0;
	set_replay_state(0);
	replay->restart_playing = 0;
	set_replay_mode(REPLAY_NOTHING);
	reset_replay_players();
	for (i = 0; i < REPLAY_PLAYERS; i++)
	{
		replay->car_data[i].initial_gear = 1;
		replay->car_data[i].initial_rpm = 0.0f;
		replay->car_data[i].initial_fuel_mass = 0.0f;
		memset(replay->car_data[i].initial_wheel_rpm, 0, sizeof replay->car_data[i].initial_wheel_rpm);
		replay->car_data[i].initial_velocity_x = 0.0f;
		replay->car_data[i].initial_velocity_y = 0.0f;
		replay->car_data[i].initial_velocity_z = 0.0f;
		replay->car_data[i].initial_velocity_w = 0.0f;
		replay->car_data[i].initial_position_x = 0.0f;
		replay->car_data[i].initial_position_y = 0.0f;
		replay->car_data[i].initial_position_z = 0.0f;
		replay->car_data[i].initial_position_w = 0.0f;
		set_zero_matrix(&replay->car_data[i].initial_attitude);
	}
	*(int *)&replay->last_index = -999;
	replay->replay_data_count = 0;
	set_replay_frame_count(0);
	replay->valid_replay = 0;
	set_replay_mode(REPLAY_NOTHING);
}

// FUNCTION: 0x5243d0
void reset_replay_players(void)
{
	int i;

	replay->last_index = -999;
	for (i = 0; i < REPLAY_PLAYERS; i++)
		reset_replay_player(i);
}

// FUNCTION: 0x5243f0
void reset_replay_player(int player)
{
	replay->car_data[player].replay_inputs = 1;
	replay->car_data[player].timer = 0;
	replay->car_data[player].initial_gear = 1;
	replay->car_data[player].initial_rpm = 0.0f;
	replay->car_data[player].initial_fuel_mass = 0.0f;
	replay->car_data[player].initial_wheel_rpm[0] = 0;
	replay->car_data[player].initial_wheel_rpm[1] = 0;
	replay->car_data[player].initial_wheel_rpm[2] = 0;
	replay->car_data[player].initial_wheel_rpm[3] = 0;
	replay->car_data[player].initial_velocity_x = 0.0f;
	replay->car_data[player].initial_velocity_y = 0.0f;
	replay->car_data[player].initial_velocity_z = 0.0f;
	replay->car_data[player].initial_velocity_w = 0.0f;
	replay->car_data[player].initial_position_x = 0.0f;
	replay->car_data[player].initial_position_y = 0.0f;
	replay->car_data[player].initial_position_z = 0.0f;
	replay->car_data[player].initial_position_w = 0.0f;
	replay->car_data[player].initial_attitude.xv.x = 0;
	replay->car_data[player].initial_attitude.xv.y = 0;
	replay->car_data[player].initial_attitude.xv.z = 0;
	replay->car_data[player].initial_attitude.xv.w = 0;
	replay->car_data[player].initial_attitude.yv.x = 0;
	replay->car_data[player].initial_attitude.yv.y = 0;
	replay->car_data[player].initial_attitude.yv.z = 0;
	replay->car_data[player].initial_attitude.yv.w = 0;
	replay->car_data[player].initial_attitude.zv.x = 0;
	replay->car_data[player].initial_attitude.zv.y = 0;
	replay->car_data[player].initial_attitude.zv.z = 0;
	replay->car_data[player].initial_attitude.zv.w = 0;
	replay->car_data[player].gearup_state = 0;
	replay->car_data[player].geardown_state = 0;
	replay->car_data[player].handbrake_state = 0;
	replay->car_data[player].reverse_state = 0;
	replay->car_data[player].clutch_state = 0;
	replay->car_data[player].steer_left_state = 0;
	replay->car_data[player].steer_right_state = 0;
	replay->car_data[player].accelerator_state = 0;
	replay->car_data[player].brake_state = 0;
	replay->car_data[player].boost_start_state = 0;
	replay->car_data[player].boost_use_state = 0;
	*(short *)&replay->car_data[player].accelerator_position = 0;
	replay->car_data[player].steering_position = 0;
}

// FUNCTION: 0x524580
void reset_replay(void)
{
	reset_replay_players();
}

// FUNCTION: 0x524590
void deinitialise_replay_system(void)
{
	set_replay_mode(REPLAY_NOTHING);
	set_replay_state(0);
	safe_free(get_game_memory_pool(REPLAY_POOL), replay);
}

// FUNCTION: 0x5245c0
int start_replay_recording(void)
{
	int i;
	int index;

	log_printf("logfile\\replay.out", "REPLAY: ------------------------------- recording file ------------------------------");
	set_replay_frame_index(0);
	set_replay_frame_count(0);
	set_replay_mode(REPLAY_RECORDING);
	set_replay_state(0);
	memset(replay->pack_data.buffer, 0, PACK_BUFFER_SIZE);
	open_pack_buffer(&replay->pack_data);
	replay_recording_started_stub(&replay->pack_data);
	replay->last_frame_rate_index = -1;
	replay->valid_replay = 0;
	replay->start_of_input_data = replay->pack_data.ptr - replay->pack_data.buffer;
	for (i = 0; i < get_gameflow_number_of_players(); i++)
		set_replay_player_controller_type(((CAR_ENTITY *)((SESSION_ENTITY *)get_session_entity()->data)->player_cars[i]->data)->car_model->physics->id,
			get_driver_profile_controller_type(i));
	index = calculate_fixed_frame_rate_index(game_delta_time);
	add_replay_frame_rate_index(index);
	set_fixed_frame_rate_index(index);
	set_game_delta_time(fixed_frame_rates[index].delta_time);
	set_rigid_body_delta_time(fixed_frame_rates[index].iteration_delta_time);
	return 1;
}

// FUNCTION: 0x5246d0
void stop_replay_recording(void)
{
	if (get_replay_mode() == REPLAY_RECORDING)
	{
		set_replay_state(0);
		add_replay_frame_rate_index(0);
		if (get_replay_frame_index())
			replay->valid_replay = 0;
		else
			replay->valid_replay = 1;
		{
			int i;
			int header_size;
			int input_size;

			replay->replay_data_count = get_replay_frame_count();
			replay->file_size = 4;
			set_replay_mode(REPLAY_NOTHING);
			for (i = 0; i < REPLAY_PLAYERS; i++)
				replay->car_data[i].replay_inputs = 1;
			header_size = replay->start_of_input_data;
			input_size = (replay->pack_data.ptr - replay->pack_data.buffer) - header_size;
			log_printf("logfile\\replay.log", "Stopped recording. File sizes:");
			log_printf("logfile\\replay.log", "\t\theader size\t\t: %d bytes, (%d Kb)", header_size, header_size / 1024);
			log_printf("logfile\\replay.log", "\t\tinput size\t\t: %d bytes, (%d Kb)", input_size, input_size / 1024);
			log_printf("logfile\\replay.log", "\t\tFrames\t\t\t: %d ", replay->replay_data_count);
		}
	}
}

// FUNCTION: 0x524820
int start_replay_playback(void)
{
	int index;

	log_printf("logfile\\replay.in", "REPLAY: ------------------------------- playing file ------------------------------");
	set_replay_mode(REPLAY_REPLAYING);
	set_replay_state(1);
	open_pack_buffer(&replay->pack_data);
	replay_playback_started_stub(&replay->pack_data);
	set_replay_frame_count(replay->replay_data_count);
	index = get_next_replay_frame_rate_index();
	set_fixed_frame_rate_index(index);
	set_game_delta_time(fixed_frame_rates[index].delta_time);
	set_rigid_body_delta_time(fixed_frame_rates[index].iteration_delta_time);
	push_events(replay_events, "Replay button mapping events");
	return 1;
}

// FUNCTION: 0x5248b0
int stop_replay_playback(void)
{
	if (get_replay_mode() == REPLAY_REPLAYING)
	{
		set_replay_state(2);
		set_replay_mode(REPLAY_NOTHING);
		return 1;
	}
	set_replay_state(0);
	return 1;
}

// FUNCTION: 0x5248f0
void set_replay_mode(int mode)
{
	replay->replay_mode = mode;
}

// FUNCTION: 0x524900
int get_replay_mode(void)
{
	return replay->replay_mode;
}

// FUNCTION: 0x524910
void set_replay_state(int state)
{
	replay->replay_state = state;
}

// FUNCTION: 0x524920
int get_replay_state(void)
{
	return replay->replay_state;
}

// FUNCTION: 0x524930
void record_model_user_inputs(CAR_MODEL *car_model)
{
	int boost_use;

	if (get_replay_mode() == REPLAY_RECORDING)
	{
		int steer_right;
		int id;
		int gearup;
		int boost_start;
		int geardown;
		int hand_brake;
		int physics_id = car_model->physics->id;
		int clutch;
		int steer_left;
		int reverse;
		int accelerate;
		int brake;

		id = physics_id;
		hand_brake = (replay->car_data[id].replay_inputs & INPUT_HAND_BRAKE) != 0;
		clutch = (replay->car_data[id].replay_inputs & INPUT_CLUTCH) != 0;
		gearup = (replay->car_data[id].replay_inputs & INPUT_GEARUP) != 0;
		geardown = (replay->car_data[id].replay_inputs & INPUT_GEARDOWN) != 0;
		reverse = (replay->car_data[id].replay_inputs & INPUT_REVERSE) != 0;
		steer_left = (replay->car_data[id].replay_inputs & INPUT_LEFT) != 0;
		steer_right = (replay->car_data[id].replay_inputs & INPUT_RIGHT) != 0;
		accelerate = (replay->car_data[id].replay_inputs & INPUT_ACCELERATE) != 0;
		brake = (replay->car_data[id].replay_inputs & INPUT_BRAKE) != 0;
		boost_start = (replay->car_data[id].replay_inputs & INPUT_BOOST_START) != 0;
		boost_use = (replay->car_data[id].replay_inputs & INPUT_BOOST_USE) != 0;

		if (hand_brake != replay->car_data[id].handbrake_state ||
			clutch != replay->car_data[id].clutch_state ||
			gearup != replay->car_data[id].gearup_state ||
			geardown != replay->car_data[id].geardown_state ||
			reverse != replay->car_data[id].reverse_state ||
			steer_left != replay->car_data[id].steer_left_state ||
			steer_right != replay->car_data[id].steer_right_state ||
			accelerate != replay->car_data[id].accelerator_state ||
			brake != replay->car_data[id].brake_state ||
			boost_start != replay->car_data[id].boost_start_state ||
			boost_use != replay->car_data[id].boost_use_state)
		{
			pack_unsigned_data(&replay->pack_data, 1, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_HAND_BRAKE) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_CLUTCH) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_GEARUP) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_GEARDOWN) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_REVERSE) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_LEFT) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_RIGHT) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_ACCELERATE) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_BRAKE) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_BOOST_START) != 0, 1);
			pack_unsigned_data(&replay->pack_data, (replay->car_data[id].replay_inputs & INPUT_BOOST_USE) != 0, 1);
			replay->car_data[id].handbrake_state = (replay->car_data[id].replay_inputs & INPUT_HAND_BRAKE) != 0;
			replay->car_data[id].clutch_state = (replay->car_data[id].replay_inputs & INPUT_CLUTCH) != 0;
			replay->car_data[id].gearup_state = (replay->car_data[id].replay_inputs & INPUT_GEARUP) != 0;
			replay->car_data[id].geardown_state = (replay->car_data[id].replay_inputs & INPUT_GEARDOWN) != 0;
			replay->car_data[id].reverse_state = (replay->car_data[id].replay_inputs & INPUT_REVERSE) != 0;
			replay->car_data[id].steer_left_state = (replay->car_data[id].replay_inputs & INPUT_LEFT) != 0;
			replay->car_data[id].steer_right_state = (replay->car_data[id].replay_inputs & INPUT_RIGHT) != 0;
			replay->car_data[id].accelerator_state = (replay->car_data[id].replay_inputs & INPUT_ACCELERATE) != 0;
			replay->car_data[id].brake_state = (replay->car_data[id].replay_inputs & INPUT_BRAKE) != 0;
			replay->car_data[id].boost_start_state = (replay->car_data[id].replay_inputs & INPUT_BOOST_START) != 0;
			replay->car_data[id].boost_use_state = (replay->car_data[id].replay_inputs & INPUT_BOOST_USE) != 0;
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack_data, 0, 1);
		if (car_model->quantized_steering_position != replay->car_data[id].steering_position ||
			car_model->quantized_accelerator_position != replay->car_data[id].accelerator_position ||
			car_model->quantized_brake_position != replay->car_data[id].brake_position)
		{
			pack_unsigned_data(&replay->pack_data, 1, 1);
			if (car_model->quantized_steering_position != replay->car_data[id].steering_position)
			{
				pack_unsigned_data(&replay->pack_data, 1, 1);
				pack_signed_data(&replay->pack_data, car_model->quantized_steering_position, 8);
				replay->car_data[id].steering_position = car_model->quantized_steering_position;
			}
			else
				pack_unsigned_data(&replay->pack_data, 0, 1);
			if (car_model->quantized_accelerator_position != replay->car_data[id].accelerator_position)
			{
				pack_unsigned_data(&replay->pack_data, 1, 1);
				pack_unsigned_data(&replay->pack_data, car_model->quantized_accelerator_position, 8);
				replay->car_data[id].accelerator_position = car_model->quantized_accelerator_position;
			}
			else
				pack_unsigned_data(&replay->pack_data, 0, 1);
			if (car_model->quantized_brake_position != replay->car_data[id].brake_position)
			{
				pack_unsigned_data(&replay->pack_data, 1, 1);
				pack_unsigned_data(&replay->pack_data, car_model->quantized_brake_position, 8);
				replay->car_data[id].brake_position = car_model->quantized_brake_position;
			}
			else
				pack_unsigned_data(&replay->pack_data, 0, 1);
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack_data, 0, 1);
	}
}

// FUNCTION: 0x5251a0
void add_replay_frame_rate_index(int index)
{
	if (get_replay_mode() == REPLAY_RECORDING)
	{
		if (replay->last_frame_rate_index != index)
		{
			pack_unsigned_data(&replay->pack_data, 1, 1);
			pack_unsigned_data(&replay->pack_data, index, 6);
			replay->last_frame_rate_index = index;
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack_data, 0, 1);
	}
}

// FUNCTION: 0x525210
int replay_model_user_inputs(CAR_MODEL *car_model)
{
	int physics_id;
	int id;
	int overflow;
	int clutch;
	int brake;
	int steer_left;
	int boost_start;
	int accelerate;
	int boost_use;
	int gearup;
	int geardown;
	int reverse;
	int steer_right;

	if (get_replay_mode() != REPLAY_REPLAYING)
		return 0;
	if (get_replay_frame_count() <= 0)
		return 0;
	physics_id = car_model->physics->id;
	id = physics_id;
	if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
	{
		int hand_brake = unpack_unsigned_data(&replay->pack_data, 1, &overflow);

		clutch = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		gearup = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		geardown = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		reverse = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		steer_left = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		steer_right = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		accelerate = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		brake = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		boost_start = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		boost_use = unpack_unsigned_data(&replay->pack_data, 1, &overflow);
		if (hand_brake)
			replay->car_data[id].replay_inputs |= INPUT_HAND_BRAKE;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_HAND_BRAKE;
		if (clutch)
			replay->car_data[id].replay_inputs |= INPUT_CLUTCH;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_CLUTCH;
		if (gearup)
			replay->car_data[id].replay_inputs |= INPUT_GEARUP;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_GEARUP;
		if (geardown)
			replay->car_data[id].replay_inputs |= INPUT_GEARDOWN;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_GEARDOWN;
		if (reverse)
			replay->car_data[id].replay_inputs |= INPUT_REVERSE;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_REVERSE;
		if (steer_left)
			replay->car_data[id].replay_inputs |= INPUT_LEFT;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_LEFT;
		if (steer_right)
			replay->car_data[id].replay_inputs |= INPUT_RIGHT;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_RIGHT;
		if (accelerate)
			replay->car_data[id].replay_inputs |= INPUT_ACCELERATE;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_ACCELERATE;
		if (brake)
			replay->car_data[id].replay_inputs |= INPUT_BRAKE;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_BRAKE;
		if (boost_start)
			replay->car_data[id].replay_inputs |= INPUT_BOOST_START;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_BOOST_START;
		if (boost_use)
			replay->car_data[id].replay_inputs |= INPUT_BOOST_USE;
		else
			replay->car_data[id].replay_inputs &= ~INPUT_BOOST_USE;
		decrement_replay_frame_count();
	}
	if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
	{
		if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
			car_model->quantized_steering_position = unpack_signed_data(&replay->pack_data, 8, &overflow);
		if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
			car_model->quantized_accelerator_position = unpack_unsigned_data(&replay->pack_data, 8, &overflow);
		if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
			car_model->quantized_brake_position = unpack_unsigned_data(&replay->pack_data, 8, &overflow);
		decrement_replay_frame_count();
	}
	return 1;
}

// FUNCTION: 0x5256e0
int get_next_replay_frame_rate_index(void)
{
	int overflow;

	if (get_replay_mode() != REPLAY_REPLAYING)
		return 0;
	if (get_replay_frame_count() <= 0)
		{
			stop_replay_playback();
			return -1;
		}
	if (unpack_unsigned_data(&replay->pack_data, 1, &overflow))
	{
		replay->last_index = unpack_unsigned_data(&replay->pack_data, 6, &overflow);
		decrement_replay_frame_count();
		if (!replay->valid_replay || get_replay_frame_count() <= 0)
		{
			stop_replay_playback();
			return -1;
		}
	}
	if (overflow)
		return -1;
	return replay->last_index;
}

// FUNCTION: 0x5257a0
void replay_recording_started_stub(PACK_DATA *pack)
{
}

// FUNCTION: 0x5257b0
void replay_playback_started_stub(PACK_DATA *pack)
{
}

// FUNCTION: 0x5257c0
int get_replay_finished(void)
{
	return replay->valid_replay;
}

// FUNCTION: 0x5257e0
void set_replay_frame_count(int count)
{
	replay_frame_count = count;
}

// FUNCTION: 0x5257f0
int get_replay_frame_count(void)
{
	return replay_frame_count;
}

// FUNCTION: 0x525800
void increment_replay_frame_count(void)
{
	replay_frame_count++;
}

// FUNCTION: 0x525810
void decrement_replay_frame_count(void)
{
	replay_frame_count--;
}

// FUNCTION: 0x525820
void set_replay_frame_index(int index)
{
	replay_frame_index = index;
}

// FUNCTION: 0x525830
int get_replay_frame_index(void)
{
	return replay_frame_index;
}

// FUNCTION: 0x525840
void replay_events(void)
{
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_ESCAPE, 0), EVENT_TYPE_PRESSED,
		gameflow_pause_race_with_ev, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_F2, 0), EVENT_TYPE_PRESSED,
		change_camera_event, 0);
	set_control_event(create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_F1, 0), EVENT_TYPE_PRESSED,
		activate_next_session_director, 0);
}

// FUNCTION: 0x5258c0
int get_replay_player_controller_type(int player)
{
	return replay->car_data[player].controller_type;
}

// FUNCTION: 0x5258e0
void set_replay_player_controller_type(int player, int value)
{
	replay->car_data[player].controller_type = value;
}
