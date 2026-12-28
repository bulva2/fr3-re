/* Object 397: updating a director every frame. File name is ours, after FR2's xx_updt.c files; update_director_entity_fn
   and overload_director_update_functions follow FR2's pattern, the other names are ours. */

#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <director.h>

void update_director_slow_motion(ENTITY *director, float time);
void update_director_time(ENTITY *director, float time);
void update_director_camera_change(ENTITY *director, float time);
void update_director_replay_camera(ENTITY *director, float time);
void update_director_end_camera(ENTITY *director);
void update_director_camera_event(ENTITY *director);
void call_director_function(ENTITY *director);
void update_director_active_cameras(ENTITY *director, float time);
void update_director_camera_shake(ENTITY *director);

// FUNCTION: 0x4e5820
void update_director_entity_fn(ENTITY *en)
{
	float time = game_delta_time;

	update_director(en, time);
}

// FUNCTION: 0x4e5840
void update_director(ENTITY *director, float time)
{
	call_director_function(director);
	switch (((DIRECTOR_ENTITY *)director->data)->active)
	{
		case 1:
		update_director_time(director, time);
		if (!((DIRECTOR_ENTITY *)director->data)->locked)
		{
			switch (((DIRECTOR_ENTITY *)director->data)->camera_sequence_active)
			{
				case 1:
					update_camera_sequence(director);
					break;
				default:
					update_director_tv_mode(director);
					break;
			}

			update_director_slow_motion(director, time);
			update_director_camera_change(director, time);
			update_director_camera_effects(director);
		}
		update_director_active_cameras(director, time);
		update_director_sound_listener(director);
		update_director_camera_shake(director);
		break;
	}
}

// FUNCTION: 0x4e58d0
void update_director_slow_motion(ENTITY *director, float time)
{
	DIRECTOR_ENTITY *data = director->data;

	switch (data->slow_motion_active)
	{
		float slow_motion_time;
		float slow_motion_time_length;

		case 1:
			slow_motion_time = data->slow_motion_time;
			slow_motion_time_length = data->slow_motion_time_length;
			slow_motion_time += time;
			data->slow_motion_time = slow_motion_time;
			if (slow_motion_time > slow_motion_time_length)
			{
				((DIRECTOR_ENTITY *)director->data)->slow_motion_active = 0;
				unzero_time_acceleration();
			}
			break;
	}
}

// FUNCTION: 0x4e5940
void update_director_time(ENTITY *director, float time)
{
	DIRECTOR_ENTITY *data = director->data;
	float data_88 = data->subject_time;

	data_88 += time;
	data->subject_time = data_88;
}

// FUNCTION: 0x4e5970
void update_director_camera_change(ENTITY *director, float time)
{
	ENTITY *camera;

	switch (get_gameflow_gameplay_type())
	{
		case 3:
			update_director_replay_camera(director, time);
			break;
		case 8:
			update_director_end_camera(director);
			break;
	}

	camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	switch (((CAMERA_ENTITY *)camera->data)->group)
	{
		case 8:
			update_director_camera_event(director);
			break;
	}
}

// FUNCTION: 0x4e59e0
void update_director_replay_camera(ENTITY *director, float time)
{
	DIRECTOR_TIMER *timer = ((DIRECTOR_ENTITY *)director->data)->player_out_timer;
	ENTITY *car = get_director_player_car(director);

	switch (((CAR_ENTITY *)car->data)->finished_flag)
	{
		case -2:
			if (timer->time > timer->time_length)
			{
				ENTITY *subject = get_director_replay_subject(director);

				if (subject)
				{
					set_director_subject(director, subject);
					set_director_tv_mode(director, 1, 1);
				}
			}
			else
			{
				timer->time += time;
				initialise_camera_position(fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
					LIST_TYPE_DIRECTOR_CAMERA_ACTIVE));
			}
			break;
	}
}

// FUNCTION: 0x4e5a70
void update_director_end_camera(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	switch (((CAMERA_ENTITY *)camera->data)->sub_type)
	{
		case 11:
		{
			ENTITY *mounting = fn_get_entity_first_child[camera->type][LIST_TYPE_CAMERA_MOUNTING](camera,
				LIST_TYPE_CAMERA_MOUNTING);
			float *camera_value = ((CAMERA_ENTITY *)camera->data)->blend;
			float *mounting_value = ((MOUNTING_ENTITY *)mounting->data)->blend;

			if (*camera_value <= 0.0f && *mounting_value <= 0.0f)
				set_active_camera_for_director(director, fn_get_entity_first_child[director->type]
					[LIST_TYPE_DIRECTOR_CAMERA_HISTORY](director, LIST_TYPE_DIRECTOR_CAMERA_HISTORY), 0, 0);
			break;
		}
	}
}

// FUNCTION: 0x4e5b20
void update_director_camera_event(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	int *event = ((CAMERA_ENTITY *)camera->data)->focus_timer;

	if (*event == 1)
	{
		set_active_camera_for_director(director, fn_get_entity_first_child[director->type]
			[LIST_TYPE_DIRECTOR_CAMERA_HISTORY](director, LIST_TYPE_DIRECTOR_CAMERA_HISTORY), 0, 0);
		start_director_slow_motion(director, ((float *)event)[3]);
	}
}

// FUNCTION: 0x4e5ba0
void call_director_function(ENTITY *director)
{
	DIRECTOR_FUNCTION function = get_director_function(director);

	if (function)
	{
		function(director);
		set_director_function(director, 0);
	}
}

// FUNCTION: 0x4e5bd0
void update_director_active_cameras(ENTITY *director, float time)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	while (camera)
	{
		update_camera(camera, time);
		camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	}
}

// FUNCTION: 0x4e5c30
void update_director_camera_shake(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	int data_b4 = ((CAMERA_ENTITY *)camera->data)->free_look;

	if (data_b4)
		set_camera_viewpoint_render_targets(camera);
	else
		set_camera_subject_render_targets(camera);
}

// FUNCTION: 0x4e5c80
void overload_director_update_functions(void)
{
	fn_update_entity[ENTITY_TYPE_DIRECTOR] = update_director_entity_fn;
}
