/* \fr3\source\entity\session\ss_updt.c. update_session_entity_fn and overload_session_update_functions are FR2's names
   (FR2's update_session_race_intro_outro_timer became update_session_race_timer, after the error message); the others
   are ours. */

#include <float.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <ev_push.h>
#include <speech.h>
#include <gameflow.h>
#include <director.h>
#include <ui_init.h>

extern int get_network_connection_type(void);
extern int get_network_race_clients_received(int *data);
extern void send_start_network_race_countdown(void);
extern void error_screen_events(void);
extern int get_ui_error_screen_drawable(void);
extern void set_disable_all_physics_flag(int a);
extern void set_rigid_body_frame_count(int a);
extern void start_replay_playback(void);
extern int get_replay_state(void);
extern void start_replay_recording(void);
extern void hud_show_countdown(void);

void update_session_race_timer(ENTITY *session);
void start_race_from_ui(ENTITY *session);
void start_race(ENTITY *session);
void give_session_cars_to_computer(ENTITY *session);
void release_cars(ENTITY *session);

// FUNCTION: 0x4ec950
void update_session_entity_fn(ENTITY *en)
{
	update_session_race_timer(en);
}

// FUNCTION: 0x4ec960
void overload_session_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_SESSION] = update_session_entity_fn;
}

// FUNCTION: 0x4ec970
void set_session_speed_limit(ENTITY *session, float value)
{
	((SESSION_ENTITY *)session->data)->speed_limit = value;
}

// FUNCTION: 0x4ec9a0
void update_session_race_timer(ENTITY *session)
{
	float timer = ((SESSION_ENTITY *)session->data)->race_timer;
	int state = get_gameflow_race_state();

	switch (state)
	{
		case 1:
		case 2:
		case 3:
		case 4:
			break;
		case 6:
			if (!get_speech_playing() && !get_camera_sequence_active(session))
			{
				if (!(int)((SESSION_ENTITY *)session->data)->race_started)
				{
					if (get_gameflow_gameflow_type() == 6)
					{
						int data;

						if (get_network_connection_type() == 1 && get_network_race_clients_received(&data))
						{
							send_start_network_race_countdown();
							start_race_from_ui(session);
						}
					}
					else
					{
						start_race(session);
						if (get_replay_state() != 1)
							start_replay_recording();
						else
							start_replay_playback();
					}
				}
				timer -= game_delta_time;
				timer = timer < 0.0f ? 0.0f : timer > 100000.0f ? 100000.0f : timer;
				((SESSION_ENTITY *)session->data)->race_timer = timer;
			}
			break;
		case 5:
			if (timer > 0.0f && timer - game_delta_time < 0.0f)
				end_race_outro_and_events();
			timer -= game_delta_time;
			timer = timer < 0.0f ? 0.0f : timer > FLT_MAX ? FLT_MAX : timer;
			((SESSION_ENTITY *)session->data)->race_timer = timer;
			break;
		default:
#line 180 "\fr3\source\entity\session\ss_updt.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("update_session_race_timer, Illegal race state type: %d", state);
			break;
	}
}

/* Hands the cars to the computer before the start. */
// FUNCTION: 0x4ecb50
void give_session_cars_to_computer(ENTITY *session)
{
	ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car)
	{
		CAR_CONTROL *control = ((CAR_ENTITY *)car->data)->car_model;
		ENTITY *driver;

		control->clutch_disabled = 1;
		model_hand_brake_on(control, 0);
		control->hand_brake_position = 1.0f;
		set_rigid_body_frame_count(0);
		driver = fn_get_entity_parent[car->type][LIST_TYPE_CAR](car, LIST_TYPE_CAR);
		if (((DRIVER_ENTITY *)driver->data)->player_index != -1)
			set_controller_vibration(((DRIVER_ENTITY *)driver->data)->player_index, 1);
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
}

// FUNCTION: 0x4ecbf0
void release_session_cars(void)
{
	release_cars(get_session_entity());
}

// FUNCTION: 0x4ecc00
void release_cars(ENTITY *session)
{
	ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car)
	{
		CAR_CONTROL *control = ((CAR_ENTITY *)car->data)->car_model;

		control->clutch_disabled = 0;
		model_hand_brake_off(control, 0);
		if (get_car_model_automatic_gearbox_enabled(control) && !control->gear)
			control->gear_up = 1;
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	set_gameflow_race_state(3);
}

// FUNCTION: 0x4ecc80
void release_session_cars_waiting_to_start(void)
{
	ENTITY *session = get_session_entity();

	if (get_gameflow_race_state() == 6)
	{
		release_cars(session);
		((SESSION_ENTITY *)session->data)->race_timer = 0.0f;
	}
}

// FUNCTION: 0x4eccb0
void start_race_from_ui(ENTITY *session)
{
	give_session_cars_to_computer(session);
	set_disable_all_physics_flag(0);
	if (get_ui_error_screen_drawable())
	{
		pop_to_stop_events();
		initialise_game_events();
		push_stop_events();
		push_events(ui_events, "UI Events");
		push_events(error_screen_events, "ui_error events");
	}
	else
		initialise_game_events();
	hud_show_countdown();
	((SESSION_ENTITY *)session->data)->race_started = 1;
}

// FUNCTION: 0x4ecd20
void start_race(ENTITY *session)
{
	give_session_cars_to_computer(session);
	set_disable_all_physics_flag(0);
	pop_session_sequence_events();
	initialise_game_events();
	hud_show_countdown();
	((SESSION_ENTITY *)session->data)->race_started = 1;
}
