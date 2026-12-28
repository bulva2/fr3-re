/* Object 433: the session's directors and the camera sequences. File name is ours (FR2's session files keep no such
   functions); get_director_entity is FR2's name, the others are ours. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <control.h>
#include <dinput.h>
#include <ev_push.h>
#include <flag582ab0.h>
#include <gameflow.h>
#include <director.h>
#include <string.h>

extern void sort_session_cars(void);
extern int get_show_hud_flag(void);

void end_camera_sequence_event(EVENT *event);

// FUNCTION: 0x4eb5a0
void create_session_directors(ENTITY *session)
{
	int number_of_players = ((SESSION_ENTITY *)session->data)->number_of_players;
	int loop = 1;

	create_director_entity(0);
	while (loop < number_of_players)
		create_director_entity(loop++);
}

// FUNCTION: 0x4eb5d0
int get_session_depth_of_field_allowed(ENTITY *session)
{
	int result = 1;
	int data_48 = ((SESSION_ENTITY *)session->data)->number_of_directors;

	if (data_48 != 1)
		result = 0;
	return result;
}

// FUNCTION: 0x4eb5f0
int get_session_heat_haze_allowed(ENTITY *session)
{
	int result = 1;
	int data_48 = ((SESSION_ENTITY *)session->data)->number_of_directors;

	if (data_48 != 1)
		result = 0;
	return result;
}

// FUNCTION: 0x4eb610
int get_session_motion_blur_allowed(ENTITY *session)
{
	int result = 1;
	int data_48 = ((SESSION_ENTITY *)session->data)->number_of_directors;
	int data_58;
	int ready;

	if (data_48 != 1)
		result = 0;
	data_58 = ((SESSION_ENTITY *)session->data)->data_58;
	if (data_58 == 1)
		result = 0;
	ready = get_show_hud_flag();
	if (!(ready == 1 && get_session_directors_in_intro(session) == 1) && ready == 1)
		result = 0;
	return result;
}

// FUNCTION: 0x4eb660
void initialise_session_directors(ENTITY *session)
{
	ENTITY *director;

	sort_session_cars();
	director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);
	while (director)
	{
		initialise_director_subject(director);
		update_director(director, 0.0f);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4eb6c0
int get_car_is_active_subject(ENTITY *session, ENTITY *subject)
{
	int found = 0;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director && !found)
	{
		int active_director = ((DIRECTOR_ENTITY *)director->data)->active;

		if (active_director == 1)
		{
			ENTITY *active = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
				LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

			if (active && active == subject)
				found = 1;
		}
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return found;
}

// FUNCTION: 0x4eb740
void create_end_camera_sequence_events(void)
{
	CONTROL_OBJECT *control = create_control_object(-1, CONTROL_TYPE_KEYBOARD, 0, DIK_RETURN, 0);

	set_control_event(control, EVENT_TYPE_PRESSED, end_camera_sequence_event, 0);
	control = create_control_object(-1, CONTROL_TYPE_JOYSTICK, 9, 0, 0);
	set_control_event(control, EVENT_TYPE_PRESSED, end_camera_sequence_event, 0);
}

// FUNCTION: 0x4eb7a0
void start_intro_camera_sequences(ENTITY *session)
{
	int push = 1;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		int group = get_director_default_camera_group(director);
		ENTITY *subject = get_director_player_car(director);

		start_camera_sequence(director, 7, group, subject, 0);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	if (get_gameflow_gameflow_type() != 6 && push == 1)
	{
		push_stop_events();
		push_events(create_end_camera_sequence_events, "Session Sequence Events");
	}
}

// FUNCTION: 0x4eb840
void start_outro_camera_sequences(ENTITY *session)
{
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		ENTITY *subject = get_director_player_car(director);

		start_camera_sequence(director, 10, 15, subject, 0);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4eb8b0
void stop_camera_sequences(ENTITY *session)
{
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		if (((DIRECTOR_ENTITY *)director->data)->camera_sequence_active == 1)
			end_camera_sequence(director);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4eb910
void pop_session_sequence_events(void)
{
	pop_to_stop_events();
}

// FUNCTION: 0x4eb920
void end_camera_sequence_event(EVENT *event)
{
	end_race_intro();
}

// FUNCTION: 0x4eb930
int get_camera_sequence_active(ENTITY *session)
{
	int active = 0;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		if (((DIRECTOR_ENTITY *)director->data)->camera_sequence_active == 1)
		{
			active = 1;
			break;
		}
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return active;
}

// FUNCTION: 0x4eb990
int get_number_of_directors_with_finished_subject(ENTITY *session)
{
	int count = 0;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		if (get_director_subject_finished(director) == 1)
			count++;
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return count;
}

// FUNCTION: 0x4eb9f0
void look_ahead_camera_event(EVENT *event)
{
	set_director_function(get_director_entity(get_session_entity(), event->player_index), change_to_look_ahead_camera);
}

// FUNCTION: 0x4eba10
void reverse_camera_event(EVENT *event)
{
	ENTITY *director = get_director_entity(get_session_entity(), event->player_index);
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	int type = ((CAMERA_ENTITY *)camera->data)->group;

	if (event->input_data == 0.0f)
	{
		if (type == 12 || type == 11)
			set_director_function(director, toggle_reverse_camera);
	}
	else
	{
		if (type != 12 && type != 11)
			set_director_function(director, toggle_reverse_camera);
	}
}

// FUNCTION: 0x4ebaa0
void change_camera_event(EVENT *event)
{
	ENTITY *session = get_session_entity();
	ENTITY *director;
	int number_active;
	int data_48;

	if (session && event->player_index >= 0 && event->player_index < maximum_local_players)
	{
		int player_index = event->player_index;
		ENTITY **cars = ((SESSION_ENTITY *)session->data)->player_cars;
		ENTITY *car = cars[player_index];

		if (car)
		{
			int control_type = ((CAR_ENTITY *)car->data)->control_type;

			if (control_type != 5)
				return;
		}
	}
	session = get_session_entity();
	director = get_director_entity(session, event->player_index);
	number_active = get_number_of_active_directors(session);
	data_48 = ((SESSION_ENTITY *)session->data)->number_of_directors;
	if (number_active == 1 && data_48 > 1)
	{
		ENTITY *other;

		director = NULL;
		other = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);
		while (other)
		{
			int active = ((DIRECTOR_ENTITY *)other->data)->active;

			if (active == 1)
				director = other;
			other = fn_get_entity_child_succ[other->type][LIST_TYPE_DIRECTOR](other, LIST_TYPE_DIRECTOR);
		}
	}
	set_director_function(director, change_to_next_player_camera);
}

// FUNCTION: 0x4ebb60
void tv_camera_event(EVENT *event)
{
	ENTITY *session = get_session_entity();

	set_director_function(get_director_entity(session, event->player_index), toggle_tv_camera);
}

// FUNCTION: 0x4ebb80
void change_subject_event(EVENT *event)
{
	change_director_subject_forwards(get_director_entity(get_session_entity(), event->player_index));
}

// FUNCTION: 0x4ebba0
void activate_next_session_director(void)
{
	ENTITY *session = get_session_entity();
	ENTITY *active = 0;
	int number;
	int number_active = 0;
	ENTITY *director;

	number = 0;
	director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);
	while (director)
	{
		int active_director = ((DIRECTOR_ENTITY *)director->data)->active;

		if (active_director == 1)
		{
			active = director;
			number_active++;
		}
		number++;
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	if (number_active == 1 && number > 1)
		set_active_director(session, ((DIRECTOR_ENTITY *)get_entity_child_succ_circular(active,
			LIST_TYPE_DIRECTOR)->data)->player_index, 1);
}

// FUNCTION: 0x4ebc50
ENTITY *get_director_entity(ENTITY *session, int player_index)
{
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		if (player_index == ((DIRECTOR_ENTITY *)director->data)->player_index)
			return director;
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return director;
}

// FUNCTION: 0x4ebca0
void set_session_directors_tv_mode(ENTITY *session, int a, int b)
{
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		set_director_tv_mode(director, a, b);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4ebd00
void set_active_director(ENTITY *session, int player_index, int data)
{
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		int index = ((DIRECTOR_ENTITY *)director->data)->player_index;

		if (index == player_index)
			activate_director(director);
		else
			deactivate_director(director);
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
}

// FUNCTION: 0x4ebd70
int get_number_of_active_directors(ENTITY *session)
{
	int number = 0;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		int active = ((DIRECTOR_ENTITY *)director->data)->active;

		if (active == 1)
			number++;
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return number;
}

// FUNCTION: 0x4ebdd0
void get_director_camera_positions(ENTITY *session, VECTOR **positions, int number)
{
	int loop;

	get_director_entity(session, 0);
	for (loop = 0; loop < number; loop++)
	{
		ENTITY *director = get_director_entity(session, loop);

		if (director)
			positions[loop] = &((CAMERA_ENTITY *)fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](
				director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE)->data)->viewpoint.position;
		else
			positions[loop] = 0;
	}
}

// FUNCTION: 0x4ebe30
int get_session_directors_in_intro(ENTITY *session)
{
	int number = 0;
	int number_waiting = 0;
	ENTITY *director = fn_get_entity_first_child[session->type][LIST_TYPE_DIRECTOR](session, LIST_TYPE_DIRECTOR);

	while (director)
	{
		ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		int type = ((CAMERA_ENTITY *)camera->data)->group;

		if (type == 7)
			number_waiting++;
		else
		{
			camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_HISTORY](director,
				LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
			if (camera)
			{
				type = ((CAMERA_ENTITY *)camera->data)->group;
				if (type == 7)
					number_waiting++;
			}
		}
		number++;
		director = fn_get_entity_child_succ[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	}
	return number_waiting == number;
}
