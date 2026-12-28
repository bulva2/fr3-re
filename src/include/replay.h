/* The replay system (src/unnamed/replay.c). Struct members, modes and inputs have FR2's names; the header's name is ours. */
#ifndef REPLAY_H
#define REPLAY_H

#include <vector.h>
#include <pack.h>

#define REPLAY_CARS 6	/* what the array has room for */

typedef enum REPLAY_MODES
{
	REPLAY_INVALID,
	REPLAY_NOTHING,
	REPLAY_RECORDING,
	REPLAY_REPLAYING,
	NUM_REPLAY_MODES
} REPLAY_MODES;

/* the inputs of a car, one bit each; the two for the boost are FR3's */
typedef enum MODEL_INPUT_TYPES
{
	INPUT_NONE = 0x1,
	INPUT_LEFT = 0x2,
	INPUT_RIGHT = 0x4,
	INPUT_ACCELERATE = 0x8,
	INPUT_BRAKE = 0x10,
	INPUT_HAND_BRAKE = 0x20,
	INPUT_CLUTCH = 0x40,
	INPUT_GEARUP = 0x80,
	INPUT_GEARDOWN = 0x100,
	INPUT_REVERSE = 0x200,
	INPUT_BOOST_START = 0x400,
	INPUT_BOOST_USE = 0x800
} MODEL_INPUT_TYPES;

typedef struct REPLAY_CAR_DATA_STRUCT
{
	int replay_inputs;					/* MODEL_INPUT_TYPES bits */
	float timer;
	unsigned char initial_gear;
	float initial_rpm;
	float initial_fuel_mass;
	int initial_wheel_rpm[4];
	float initial_velocity_x;
	float initial_velocity_y;
	float initial_velocity_z;
	float initial_velocity_w;
	float initial_position_x;
	float initial_position_y;
	float initial_position_z;
	float initial_position_w;
	VIEWPOINT initial_attitude;
	int gearup_state;					/* the inputs of the last recorded frame */
	int geardown_state;
	int handbrake_state;
	int reverse_state;
	int clutch_state;
	int steer_left_state;
	int steer_right_state;
	int accelerator_state;
	int brake_state;
	int boost_start_state;
	int boost_use_state;
	unsigned char accelerator_position;
	unsigned char brake_position;
	signed char steering_position;
	int controller_type;
} REPLAY_CAR_DATA;

typedef struct
{
	int file_size;
	unsigned char restart_playing;
	int replay_state;
	int replay_mode;
	REPLAY_CAR_DATA car_data[REPLAY_CARS];
	short last_index;
	short last_frame_rate_index;
	int start_of_input_data;
	int replay_data_count;
	unsigned char valid_replay;
	PACK_DATA pack_data;
} REPLAY;

extern REPLAY *replay;
extern void initialise_replay_system(void);
extern void deinitialise_replay_system(void);
extern void reset_replay(void);
extern void reset_replay_players(void);
extern void reset_replay_player(int player);
extern int start_replay_recording(void);
extern void stop_replay_recording(void);
extern int start_replay_playback(void);
extern int stop_replay_playback(void);
extern void set_replay_mode(int mode);
extern int get_replay_mode(void);
extern void set_replay_state(int state);
extern int get_replay_state(void);
extern void add_replay_frame_rate_index(int index);
extern int get_next_replay_frame_rate_index(void);
extern int get_replay_finished(void);
extern void set_replay_frame_count(int count);
extern int get_replay_frame_count(void);
extern void increment_replay_frame_count(void);
extern void decrement_replay_frame_count(void);
extern void set_replay_frame_index(int index);
extern int get_replay_frame_index(void);
extern void replay_events(void);
extern int get_replay_player_controller_type(int player);
extern void set_replay_player_controller_type(int player, int type);

#endif
