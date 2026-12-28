/* \fr3\source\entity\people\director\director.c. get_director_player_mode and set_active_camera_for_director are FR2's
   names, the others ours. */

#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <director.h>

char *director_camera_group_type_names[] =
{
	"DIRECTOR_CAMERA_GROUP_TYPE_INVALID",
	"DIRECTOR_CAMERA_GROUP_TYPE_BONNET",
	"DIRECTOR_CAMERA_GROUP_TYPE_CHASE_HIGH",
	"DIRECTOR_CAMERA_GROUP_TYPE_CHASE_LOW",
	"DIRECTOR_CAMERA_GROUP_TYPE_DEBUG",
	"DIRECTOR_CAMERA_GROUP_TYPE_FINISH_LINE_REPLAY",
	"DIRECTOR_CAMERA_GROUP_TYPE_HILL_CLIMB",
	"DIRECTOR_CAMERA_GROUP_TYPE_INTRO",
	"DIRECTOR_CAMERA_GROUP_TYPE_LOOK_AHEAD",
	"DIRECTOR_CAMERA_GROUP_TYPE_MIRROR",
	"DIRECTOR_CAMERA_GROUP_TYPE_OUTRO",
	"DIRECTOR_CAMERA_GROUP_TYPE_REVERSE_BONNET",
	"DIRECTOR_CAMERA_GROUP_TYPE_REVERSE_CHASE",
	"DIRECTOR_CAMERA_GROUP_TYPE_SUBJECT_TRANSITION",
	"DIRECTOR_CAMERA_GROUP_TYPE_TUG_OF_WAR",
	"DIRECTOR_CAMERA_GROUP_TYPE_TV_CAR",
	"DIRECTOR_CAMERA_GROUP_TYPE_TV_TRACK"
};

char *director_viewport_aspect_ratio_type_names[] =
{
	"DIRECTOR_VIEWPORT_ASPECT_RATIO_TYPE_INVALID",
	"DIRECTOR_VIEWPORT_ASPECT_RATIO_TYPE_4_3",
	"DIRECTOR_VIEWPORT_ASPECT_RATIO_TYPE_16_9"
};

char *director_viewport_config_type_names[] =
{
	"DIRECTOR_VIEWPORT_CONFIG_TYPE_NAMES",
	"DIRECTOR_VIEWPORT_CONFIG_TYPE_SINGLE_FORCED",
	"DIRECTOR_VIEWPORT_CONFIG_TYPE_STANDARD"
};

// FUNCTION: 0x4e5c90
void activate_director(ENTITY *director)
{
	((DIRECTOR_ENTITY *)director->data)->active = 1;
	initialise_director_subject(director);
}

// FUNCTION: 0x4e5cb0
void deactivate_director(ENTITY *director)
{
	DIRECTOR_ENTITY *data = director->data;
	int player_index = data->player_index;

	set_application_render_target_drawable(player_index, 0, 0);
	set_application_render_target_drawable(player_index, 1, 0);
	data->active = 0;
	((DIRECTOR_ENTITY *)director->data)->camera_sequence_active = 0;
	unlink_entity_children(director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
}

// FUNCTION: 0x4e5d00
void start_director_slow_motion(ENTITY *director, float time_length)
{
	((DIRECTOR_ENTITY *)director->data)->slow_motion_active = 1;
	((DIRECTOR_ENTITY *)director->data)->slow_motion_time = 0.0f;
	((DIRECTOR_ENTITY *)director->data)->slow_motion_time_length = time_length;
	zero_time_acceleration(0);
}

// FUNCTION: 0x4e5d40
DIRECTOR_FUNCTION get_director_function(ENTITY *director)
{
	return ((DIRECTOR_ENTITY *)director->data)->function;
}

// FUNCTION: 0x4e5d50
void set_director_function(ENTITY *director, DIRECTOR_FUNCTION function)
{
	((DIRECTOR_ENTITY *)director->data)->function = function;
}

// FUNCTION: 0x4e5d60
int get_director_default_camera_group(ENTITY *director)
{
	int type = get_driver_profile_default_camera(((DIRECTOR_ENTITY *)director->data)->player_index);
	int group;

	switch (type)
	{
		case 1:
			group = 1;
			break;
		case 2:
			if (get_gameflow_gameflow_type() == 3)
				group = 3;
			else
				group = 2;
			break;
		case 3:
			group = 3;
			break;
		default:
			group = 0;
#line 225 "\fr3\source\entity\people\director\director.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Default Camera Group Type %d", type);
			break;
	}

	return group;
}

// FUNCTION: 0x4e5dd0
DIRECTOR_VIEWPORT *get_director_viewport(ENTITY *director)
{
	ENTITY *session;
	int player_index;
	int number;
	DIRECTOR_VIEWPORT (**viewports)[2][2];
	int count;
	DIRECTOR_VIEWPORT (*viewport)[2][2];

	viewports = ((DIRECTOR_ENTITY *)director->data)->viewports;
	session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	player_index = ((DIRECTOR_ENTITY *)director->data)->player_index;
	count = ((SESSION_ENTITY *)session->data)->number_of_players;
	count--;
	number = count >= 0 ? count : 0;
	viewport = viewports[get_director_player_mode(director)];
	if (get_driver_profile_screen_mode() == 2)
		return &viewport[2][number][player_index];
	return &viewport[1][number][player_index];
}

// FUNCTION: 0x4e5e70
int get_director_player_mode(ENTITY *director)
{
	int mode = 2;
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);

	if (get_number_of_active_directors(session) == 1)
		mode = 1;
	return mode;
}

// FUNCTION: 0x4e5eb0
void set_director_viewport_size(DIRECTOR_VIEWPORT *viewport, int aspect_ratio)
{
	switch (aspect_ratio)
	{
		case 1:
			viewport->width = 4.0f;
			viewport->height = 3.0f;
			break;
		case 2:
			viewport->width = 16.0f;
			viewport->height = 9.0f;
			break;
		default:
			viewport->width = 0.0f;
			viewport->height = 0.0f;
#line 369 "\fr3\source\entity\people\director\director.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid Director Viewport Aspect Ratio Type %d", aspect_ratio);
			break;
	}

	viewport->width = (viewport->x2 - viewport->x1) * viewport->width;
	viewport->height = (viewport->y2 - viewport->y1) * viewport->height;
}

// FUNCTION: 0x4e5f30
void set_active_camera_for_director(ENTITY *director, ENTITY *camera, int instant, int data)
{
	int data_110;

	get_session_entity();
	data_110 = ((DIRECTOR_ENTITY *)director->data)->locked;
	if (!data_110)
	{
		ENTITY *active = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
			LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

		if (active != camera)
		{
			if (active)
			{
				unlink_entity_children(director, LIST_TYPE_DIRECTOR_CAMERA_HISTORY);
				insert_entity_into_parents_child_list(active, LIST_TYPE_DIRECTOR_CAMERA_HISTORY, director, 0);
			}
			initialise_director_active_camera(director, camera, data);
			if (instant == 1)
			{
				((DIRECTOR_ENTITY *)director->data)->motion_blur_value = 1.0f;
				((DIRECTOR_ENTITY *)director->data)->motion_blur = 1;
			}
			else
			{
				start_director_camera_transition(director);
				((DIRECTOR_ENTITY *)director->data)->motion_blur = 0;
			}
		}
	}
}

// FUNCTION: 0x4e5ff0
void activate_director_secondary_camera(ENTITY *director, ENTITY *camera)
{
	int id = ((CAMERA_ENTITY *)camera->data)->secondary_group;
	ENTITY *new_camera = get_next_director_camera_in_groups(director, 0, &id, 1);

	if (new_camera)
	{
		reinitialise_camera_entity(new_camera, 0);
		insert_entity_into_parents_child_list(new_camera, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE, director, 0);
	}
}

// FUNCTION: 0x4e6050
void update_director_shake(ENTITY *director, float time)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	ENTITY *mounting;
	CAMERA_SHAKE *shake = ((CAMERA_ENTITY *)camera->data)->shake;

	if (shake)
		set_camera_shake_speed(camera, time);
	mounting = fn_get_entity_first_child[camera->type][LIST_TYPE_CAMERA_MOUNTING](camera, LIST_TYPE_CAMERA_MOUNTING);
	shake = ((MOUNTING_ENTITY *)mounting->data)->shake;
	if (shake)
		set_mounting_shake_speed(mounting, time);
}
