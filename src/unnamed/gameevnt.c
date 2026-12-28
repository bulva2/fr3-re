/* Object 258 (0x499d60-0x499ee5): the game's own input events and what happens when the window loses the focus.
   File name and function names are ours (FR2's game events file has none of these). */

#include <control.h>
#include <entity.h>
#include <ent_data.h>
#include <ev_push.h>
#include <game.h>
#include <gameflow.h>
#include <gf_extrn.h>

extern void activate_global_input_event(int player_index, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function,
	int custom_data, int pass_on);
extern void deactivate_global_input_event(int player_index, EVENT_TYPE event_type);
extern void set_time_acceleration(float time_accel);
extern void change_camera_event(EVENT *event);
extern void change_subject_event(EVENT *event);
extern void set_device_lost_function(void (*function)(void));
extern void set_device_restored_function(void (*function)(void));
extern int get_player_race_running(void);

void exit_attract_mode_event(EVENT *ev);
void window_focus_lost(void);
void restore_time_acceleration(void);

// FUNCTION: 0x499d60
void set_game_focus_lost_function(void)
{
	set_device_lost_function(window_focus_lost);
}

// FUNCTION: 0x499d70
void activate_attract_mode_exit_event(void)
{
	activate_global_input_event(0, 1, exit_attract_mode_event, 0, 1);
}

// FUNCTION: 0x499d90
void exit_attract_mode_event(EVENT *ev)
{
	deactivate_global_input_event(0, 1);
	exit_attract_mode(ev);
}

// FUNCTION: 0x499db0
void initialise_session_events(void)
{
	set_control_event(create_control_object(-1, 0, 0, 0x3b, 0), 1, change_camera_event, 0);
	set_control_event(create_control_object(-1, 0, 0, 0x3f, 0), 1, change_subject_event, 0);
}

// FUNCTION: 0x499e10
void gameevnt_stub_499e10(void)
{
}

// FUNCTION: 0x499e20
void initialise_attract_mode_events(void)
{
	set_control_event(create_control_object(-1, 0, 0, 1, 0), 1, exit_attract_mode, 0);
}

// FUNCTION: 0x499e50
void set_exit_race_outro_event(void)
{
	set_control_event(create_control_object(-1, 0, 0, 1, 0), 1, exit_race_outro_callback, 0);
}

// FUNCTION: 0x499e80
void restore_time_acceleration(void)
{
	set_time_acceleration(1.0f);
}

// FUNCTION: 0x499e90
void window_focus_lost(void)
{
	ENTITY *session;

	if (get_attract_mode_running())
		exit_attract_mode(0);
	session = get_session_entity();
	if (!session || ((SESSION_ENTITY *)session->data)->ingame_paused_flag)
		return;
	if (get_player_race_running() && get_gameflow_race_state() != 6)
	{
		gameflow_pause_race(0);
		set_device_restored_function(0);
		return;
	}
	set_time_acceleration(0.0f);
	set_device_restored_function(restore_time_acceleration);
}
