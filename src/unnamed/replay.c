/* The replay system: one big buffer, allocated once, holding a recording of both players' cars and the frame rate
   index of every frame, plus the state machine that records and plays it back. Links immediately before backrend.c,
   so it belongs to \fr3\source\backrend\; the original file name is unknown (the logs it resets are
   logfile\replay.log, logfile\replay.out and logfile\replay.in). Names are ours, except the fields timeaccl.c
   already knew (mode, finished). Original range 0x524280-0x5258ff. */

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

#define REPLAY_POOL 0x3f
#define REPLAY_PLAYERS 2	/* the session's player cars */
#define REPLAY_CARS 6	/* what the array has room for */

#define REPLAY_MODE_IDLE 1
#define REPLAY_MODE_RECORDING 2
#define REPLAY_MODE_PLAYING 3

typedef struct
{
	int data_0;
	int data_4;
	unsigned char data_8;
	unsigned char data_9[3];
	float data_c;
	float data_10;
	int data_14[4];
	float data_24;
	float data_28;
	float data_2c;
	float data_30;
	float data_34;
	float data_38;
	float data_3c;
	float data_40;
	VIEWPOINT viewpoint;
	int data_84;
	int data_88;
	int data_8c;
	int data_90;
	int data_94;
	int data_98;
	int data_9c;
	int data_a0;
	int data_a4;
	int data_a8;
	int data_ac;
	unsigned char data_b0;
	unsigned char data_b1;
	unsigned char data_b2;
	unsigned char data_b3;
	int data_b4;
} REPLAY_PLAYER;

typedef struct
{
	int data_0;
	unsigned char finished;
	unsigned char data_5[3];
	int state;
	int mode;
	REPLAY_PLAYER players[REPLAY_CARS];
	short data_460;
	short data_462;
	int data_464;
	int data_468;
	unsigned char data_46c;
	unsigned char data_46d[3];
	PACK_DATA pack;
} REPLAY;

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

void reset_replay_player(int player);
void set_replay_state(int state);
void set_replay_mode(int mode);
void set_replay_frame_index(int index);
void add_replay_frame_rate_index(int index);
void set_replay_player_data_b4(int player, int value);
int get_replay_frame_index(void);
int get_replay_frame_count(void);
int get_replay_mode(void);
int get_next_replay_frame_rate_index(void);
void replay_events(void);
void increment_replay_frame_count(void);
void set_replay_frame_count(int count);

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
	replay->data_0 = 0;
	set_replay_state(0);
	replay->finished = 0;
	set_replay_mode(REPLAY_MODE_IDLE);
	reset_replay_players();
	for (i = 0; i < REPLAY_PLAYERS; i++)
	{
		replay->players[i].data_8 = 1;
		replay->players[i].data_c = 0.0f;
		replay->players[i].data_10 = 0.0f;
		memset(replay->players[i].data_14, 0, sizeof replay->players[i].data_14);
		replay->players[i].data_24 = 0.0f;
		replay->players[i].data_28 = 0.0f;
		replay->players[i].data_2c = 0.0f;
		replay->players[i].data_30 = 0.0f;
		replay->players[i].data_34 = 0.0f;
		replay->players[i].data_38 = 0.0f;
		replay->players[i].data_3c = 0.0f;
		replay->players[i].data_40 = 0.0f;
		set_zero_matrix(&replay->players[i].viewpoint);
	}
	*(int *)&replay->data_460 = -999;
	replay->data_468 = 0;
	set_replay_frame_count(0);
	replay->data_46c = 0;
	set_replay_mode(REPLAY_MODE_IDLE);
}

// FUNCTION: 0x5243d0
void reset_replay_players(void)
{
	int i;

	replay->data_460 = -999;
	for (i = 0; i < REPLAY_PLAYERS; i++)
		reset_replay_player(i);
}

// FUNCTION: 0x5243f0
void reset_replay_player(int player)
{
	replay->players[player].data_0 = 1;
	replay->players[player].data_4 = 0;
	replay->players[player].data_8 = 1;
	replay->players[player].data_c = 0.0f;
	replay->players[player].data_10 = 0.0f;
	replay->players[player].data_14[0] = 0;
	replay->players[player].data_14[1] = 0;
	replay->players[player].data_14[2] = 0;
	replay->players[player].data_14[3] = 0;
	replay->players[player].data_24 = 0.0f;
	replay->players[player].data_28 = 0.0f;
	replay->players[player].data_2c = 0.0f;
	replay->players[player].data_30 = 0.0f;
	replay->players[player].data_34 = 0.0f;
	replay->players[player].data_38 = 0.0f;
	replay->players[player].data_3c = 0.0f;
	replay->players[player].data_40 = 0.0f;
	replay->players[player].viewpoint.xv.x = 0;
	replay->players[player].viewpoint.xv.y = 0;
	replay->players[player].viewpoint.xv.z = 0;
	replay->players[player].viewpoint.xv.w = 0;
	replay->players[player].viewpoint.yv.x = 0;
	replay->players[player].viewpoint.yv.y = 0;
	replay->players[player].viewpoint.yv.z = 0;
	replay->players[player].viewpoint.yv.w = 0;
	replay->players[player].viewpoint.zv.x = 0;
	replay->players[player].viewpoint.zv.y = 0;
	replay->players[player].viewpoint.zv.z = 0;
	replay->players[player].viewpoint.zv.w = 0;
	replay->players[player].data_84 = 0;
	replay->players[player].data_88 = 0;
	replay->players[player].data_8c = 0;
	replay->players[player].data_90 = 0;
	replay->players[player].data_94 = 0;
	replay->players[player].data_98 = 0;
	replay->players[player].data_9c = 0;
	replay->players[player].data_a0 = 0;
	replay->players[player].data_a4 = 0;
	replay->players[player].data_a8 = 0;
	replay->players[player].data_ac = 0;
	*(short *)&replay->players[player].data_b0 = 0;
	replay->players[player].data_b2 = 0;
}

// FUNCTION: 0x524580
void reset_replay(void)
{
	reset_replay_players();
}

// FUNCTION: 0x524590
void deinitialise_replay_system(void)
{
	set_replay_mode(REPLAY_MODE_IDLE);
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
	set_replay_mode(REPLAY_MODE_RECORDING);
	set_replay_state(0);
	memset(replay->pack.buffer, 0, PACK_BUFFER_SIZE);
	open_pack_buffer(&replay->pack);
	replay_recording_started_stub(&replay->pack);
	replay->data_462 = -1;
	replay->data_46c = 0;
	replay->data_464 = replay->pack.ptr - replay->pack.buffer;
	for (i = 0; i < get_gameflow_number_of_players(); i++)
		set_replay_player_data_b4(**(signed char **)((CAR_ENTITY *)((SESSION_ENTITY *)get_session_entity()->data)->player_cars[i]->data)->car_model->data_0,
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
	if (get_replay_mode() == REPLAY_MODE_RECORDING)
	{
		set_replay_state(0);
		add_replay_frame_rate_index(0);
		if (get_replay_frame_index())
			replay->data_46c = 0;
		else
			replay->data_46c = 1;
		{
			int i;
			int header_size;
			int input_size;

			replay->data_468 = get_replay_frame_count();
			replay->data_0 = 4;
			set_replay_mode(REPLAY_MODE_IDLE);
			for (i = 0; i < REPLAY_PLAYERS; i++)
				replay->players[i].data_0 = 1;
			header_size = replay->data_464;
			input_size = (replay->pack.ptr - replay->pack.buffer) - header_size;
			log_printf("logfile\\replay.log", "Stopped recording. File sizes:");
			log_printf("logfile\\replay.log", "\t\theader size\t\t: %d bytes, (%d Kb)", header_size, header_size / 1024);
			log_printf("logfile\\replay.log", "\t\tinput size\t\t: %d bytes, (%d Kb)", input_size, input_size / 1024);
			log_printf("logfile\\replay.log", "\t\tFrames\t\t\t: %d ", replay->data_468);
		}
	}
}

// FUNCTION: 0x524820
int start_replay_playback(void)
{
	int index;

	log_printf("logfile\\replay.in", "REPLAY: ------------------------------- playing file ------------------------------");
	set_replay_mode(REPLAY_MODE_PLAYING);
	set_replay_state(1);
	open_pack_buffer(&replay->pack);
	replay_playback_started_stub(&replay->pack);
	set_replay_frame_count(replay->data_468);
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
	if (get_replay_mode() == REPLAY_MODE_PLAYING)
	{
		set_replay_state(2);
		set_replay_mode(REPLAY_MODE_IDLE);
		return 1;
	}
	set_replay_state(0);
	return 1;
}

// FUNCTION: 0x5248f0
void set_replay_mode(int mode)
{
	replay->mode = mode;
}

// FUNCTION: 0x524900
int get_replay_mode(void)
{
	return replay->mode;
}

// FUNCTION: 0x524910
void set_replay_state(int state)
{
	replay->state = state;
}

// FUNCTION: 0x524920
int get_replay_state(void)
{
	return replay->state;
}

// FUNCTION: 0x524930
void record_model_user_inputs(CAR_CONTROL *car_model)
{
	int flag_11;

	if (get_replay_mode() == REPLAY_MODE_RECORDING)
	{
		int flag_1;
		int id;
		int flag_4;
		int flag_3;
		int flag_2;
		int flag_5;
		int physics_id = **(signed char **)car_model->data_0;
		int flag_7;
		int flag_6;
		int flag_9;
		int flag_10;
		int flag_8;

		id = physics_id;
		flag_5 = (replay->players[id].data_0 & 0x20) != 0;
		flag_6 = (replay->players[id].data_0 & 0x40) != 0;
		flag_7 = (replay->players[id].data_0 & 0x80) != 0;
		flag_8 = (replay->players[id].data_0 & 0x100) != 0;
		flag_9 = (replay->players[id].data_0 & 0x200) != 0;
		flag_1 = (replay->players[id].data_0 & 0x02) != 0;
		flag_2 = (replay->players[id].data_0 & 0x04) != 0;
		flag_3 = (replay->players[id].data_0 & 0x08) != 0;
		flag_4 = (replay->players[id].data_0 & 0x10) != 0;
		flag_10 = (replay->players[id].data_0 & 0x400) != 0;
		flag_11 = (replay->players[id].data_0 & 0x800) != 0;

		if (flag_5 != replay->players[id].data_8c ||
			flag_6 != replay->players[id].data_94 ||
			flag_7 != replay->players[id].data_84 ||
			flag_8 != replay->players[id].data_88 ||
			flag_9 != replay->players[id].data_90 ||
			flag_1 != replay->players[id].data_98 ||
			flag_2 != replay->players[id].data_9c ||
			flag_3 != replay->players[id].data_a0 ||
			flag_4 != replay->players[id].data_a4 ||
			flag_10 != replay->players[id].data_a8 ||
			flag_11 != replay->players[id].data_ac)
		{
			pack_unsigned_data(&replay->pack, 1, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x20) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x40) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x80) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x100) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x200) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x02) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x04) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x08) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x10) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x400) != 0, 1);
			pack_unsigned_data(&replay->pack, (replay->players[id].data_0 & 0x800) != 0, 1);
			replay->players[id].data_8c = (replay->players[id].data_0 & 0x20) != 0;
			replay->players[id].data_94 = (replay->players[id].data_0 & 0x40) != 0;
			replay->players[id].data_84 = (replay->players[id].data_0 & 0x80) != 0;
			replay->players[id].data_88 = (replay->players[id].data_0 & 0x100) != 0;
			replay->players[id].data_90 = (replay->players[id].data_0 & 0x200) != 0;
			replay->players[id].data_98 = (replay->players[id].data_0 & 0x02) != 0;
			replay->players[id].data_9c = (replay->players[id].data_0 & 0x04) != 0;
			replay->players[id].data_a0 = (replay->players[id].data_0 & 0x08) != 0;
			replay->players[id].data_a4 = (replay->players[id].data_0 & 0x10) != 0;
			replay->players[id].data_a8 = (replay->players[id].data_0 & 0x400) != 0;
			replay->players[id].data_ac = (replay->players[id].data_0 & 0x800) != 0;
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack, 0, 1);
		if (car_model->data_13[0] != replay->players[id].data_b2 ||
			car_model->data_5[8] != replay->players[id].data_b0 ||
			car_model->data_5[9] != replay->players[id].data_b1)
		{
			pack_unsigned_data(&replay->pack, 1, 1);
			if (car_model->data_13[0] != replay->players[id].data_b2)
			{
				pack_unsigned_data(&replay->pack, 1, 1);
				pack_signed_data(&replay->pack, *(int *)&car_model->data_5[0xb] >> 24, 8);
				replay->players[id].data_b2 = car_model->data_13[0];
			}
			else
				pack_unsigned_data(&replay->pack, 0, 1);
			if (car_model->data_5[8] != replay->players[id].data_b0)
			{
				pack_unsigned_data(&replay->pack, 1, 1);
				pack_unsigned_data(&replay->pack, car_model->data_5[8], 8);
				replay->players[id].data_b0 = car_model->data_5[8];
			}
			else
				pack_unsigned_data(&replay->pack, 0, 1);
			if (car_model->data_5[9] != replay->players[id].data_b1)
			{
				pack_unsigned_data(&replay->pack, 1, 1);
				pack_unsigned_data(&replay->pack, car_model->data_5[9], 8);
				replay->players[id].data_b1 = car_model->data_5[9];
			}
			else
				pack_unsigned_data(&replay->pack, 0, 1);
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack, 0, 1);
	}
}

// FUNCTION: 0x5251a0
void add_replay_frame_rate_index(int index)
{
	if (get_replay_mode() == REPLAY_MODE_RECORDING)
	{
		if (replay->data_462 != index)
		{
			pack_unsigned_data(&replay->pack, 1, 1);
			pack_unsigned_data(&replay->pack, index, 6);
			replay->data_462 = index;
			increment_replay_frame_count();
		}
		else
			pack_unsigned_data(&replay->pack, 0, 1);
	}
}

// FUNCTION: 0x525210
int replay_model_user_inputs(CAR_CONTROL *car_model)
{
	int physics_id;
	int id;
	int overflow;
	int value_6;
	int value_4;
	int value_1;
	int value_10;
	int value_3;
	int value_11;
	int value_7;
	int value_8;
	int value_9;
	int value_2;

	if (get_replay_mode() != REPLAY_MODE_PLAYING)
		return 0;
	if (get_replay_frame_count() <= 0)
		return 0;
	physics_id = **(signed char **)car_model->data_0;
	id = physics_id;
	if (unpack_unsigned_data(&replay->pack, 1, &overflow))
	{
		int value_5 = unpack_unsigned_data(&replay->pack, 1, &overflow);

		value_6 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_7 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_8 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_9 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_1 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_2 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_3 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_4 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_10 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		value_11 = unpack_unsigned_data(&replay->pack, 1, &overflow);
		if (value_5)
			replay->players[id].data_0 |= 0x20;
		else
			replay->players[id].data_0 &= ~0x20;
		if (value_6)
			replay->players[id].data_0 |= 0x40;
		else
			replay->players[id].data_0 &= ~0x40;
		if (value_7)
			replay->players[id].data_0 |= 0x80;
		else
			replay->players[id].data_0 &= ~0x80;
		if (value_8)
			replay->players[id].data_0 |= 0x100;
		else
			replay->players[id].data_0 &= ~0x100;
		if (value_9)
			replay->players[id].data_0 |= 0x200;
		else
			replay->players[id].data_0 &= ~0x200;
		if (value_1)
			replay->players[id].data_0 |= 0x02;
		else
			replay->players[id].data_0 &= ~0x02;
		if (value_2)
			replay->players[id].data_0 |= 0x04;
		else
			replay->players[id].data_0 &= ~0x04;
		if (value_3)
			replay->players[id].data_0 |= 0x08;
		else
			replay->players[id].data_0 &= ~0x08;
		if (value_4)
			replay->players[id].data_0 |= 0x10;
		else
			replay->players[id].data_0 &= ~0x10;
		if (value_10)
			replay->players[id].data_0 |= 0x400;
		else
			replay->players[id].data_0 &= ~0x400;
		if (value_11)
			replay->players[id].data_0 |= 0x800;
		else
			replay->players[id].data_0 &= ~0x800;
		decrement_replay_frame_count();
	}
	if (unpack_unsigned_data(&replay->pack, 1, &overflow))
	{
		if (unpack_unsigned_data(&replay->pack, 1, &overflow))
			car_model->data_13[0] = unpack_signed_data(&replay->pack, 8, &overflow);
		if (unpack_unsigned_data(&replay->pack, 1, &overflow))
			car_model->data_5[8] = unpack_unsigned_data(&replay->pack, 8, &overflow);
		if (unpack_unsigned_data(&replay->pack, 1, &overflow))
			car_model->data_5[9] = unpack_unsigned_data(&replay->pack, 8, &overflow);
		decrement_replay_frame_count();
	}
	return 1;
}

// FUNCTION: 0x5256e0
int get_next_replay_frame_rate_index(void)
{
	int overflow;

	if (get_replay_mode() != REPLAY_MODE_PLAYING)
		return 0;
	if (get_replay_frame_count() <= 0)
		{
			stop_replay_playback();
			return -1;
		}
	if (unpack_unsigned_data(&replay->pack, 1, &overflow))
	{
		replay->data_460 = unpack_unsigned_data(&replay->pack, 6, &overflow);
		decrement_replay_frame_count();
		if (!replay->data_46c || get_replay_frame_count() <= 0)
		{
			stop_replay_playback();
			return -1;
		}
	}
	if (overflow)
		return -1;
	return replay->data_460;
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
	return replay->data_46c;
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
int get_replay_player_data_b4(int player)
{
	return replay->players[player].data_b4;
}

// FUNCTION: 0x5258e0
void set_replay_player_data_b4(int player, int value)
{
	replay->players[player].data_b4 = value;
}
