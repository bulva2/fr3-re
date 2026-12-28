/* Object 403 (file name unknown; between dt_dstry.c and dt_funcs.c): what a director's camera does to the picture: motion blur after
   a camera change, heat haze and depth of field, which depend on the camera's distance to its subject and its field of view.
   Function names are ours, after FR2's update_director_camera_blend_motion_blur_value. Original range 0x4e3970-0x4e3d27. */

#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>
#include <director.h>
#include <trackdb.h>

#define MAX_FIELD_OF_VIEW 45.0f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

extern int get_session_depth_of_field_allowed(ENTITY *session);
extern int get_session_heat_haze_allowed(ENTITY *session);
extern int get_session_motion_blur_allowed(ENTITY *session);
extern VECTOR get_director_subject_position(ENTITY *subject);
extern void set_transition_state(int state);

void update_director_camera_motion_blur(ENTITY *director);

// FUNCTION: 0x4e3970
void update_director_camera_effects(ENTITY *director)
{
	update_director_camera_motion_blur(director);
}

// FUNCTION: 0x4e3980
void update_director_camera_motion_blur(ENTITY *director)
{
	DIRECTOR_ENTITY *data = director->data;
	float motion_blur = data->motion_blur_value;

	if (motion_blur > 0.0f)
	{
		motion_blur -= game_delta_time * 0.3f;
		motion_blur = CLAMP(motion_blur, 0.0f, 1.0f);
		((DIRECTOR_ENTITY *)director->data)->motion_blur_value = motion_blur;
	}
	else
		data->motion_blur = 0;
}

// FUNCTION: 0x4e3a00
float get_director_camera_subject_distance(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	VECTOR subject_position;
	VECTOR position;
	VECTOR difference;

	position = ((CAMERA_ENTITY *)camera->data)->viewpoint.position;
	subject_position = get_director_subject_position(fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director,
		LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT));
	difference.x = subject_position.x - position.x;
	difference.y = subject_position.y - position.y;
	difference.z = subject_position.z - position.z;
	difference.w = subject_position.w - position.w;
	return vector_xyz_magnitude(&difference);
}

// FUNCTION: 0x4e3aa0
int get_director_camera_depth_of_field(ENTITY *director, float *intensity, float *depth)
{
	int active = 0;

	if (get_session_depth_of_field_allowed(get_session_entity()) == 1)
	{
		int depth_of_field = ((DIRECTOR_ENTITY *)director->data)->depth_of_field;

		if (depth_of_field == 1)
		{
			ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
			float distance;
			float field_of_view;
			float zoom;

			active = 1;
			distance = get_director_camera_subject_distance(director);
			field_of_view = ((CAMERA_ENTITY *)camera->data)->field_of_view;
			distance += 5.0f;
			zoom = CLAMP(field_of_view, 0.0f, MAX_FIELD_OF_VIEW) / MAX_FIELD_OF_VIEW;
			*depth = distance + distance * zoom;
			*intensity = 1.0f - zoom;
		}
	}
	return active;
}

// FUNCTION: 0x4e3b80
int get_director_camera_heat_haze(ENTITY *director, float *intensity)
{
	int active = 0;

	if (get_session_heat_haze_allowed(fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR)) == 1)
	{
		int heat_haze = ((DIRECTOR_ENTITY *)director->data)->heat_haze;

		if (heat_haze == 1)
		{
			ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
				LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
			float distance;
			float field_of_view;
			float zoom;

			distance = get_director_camera_subject_distance(director);
			active = 1;
			field_of_view = ((CAMERA_ENTITY *)camera->data)->field_of_view;
			zoom = CLAMP(field_of_view, 0.0f, MAX_FIELD_OF_VIEW) / MAX_FIELD_OF_VIEW;
			*intensity = get_track_heathaze_strength() * zoom;
		}
	}
	return active;
}

// FUNCTION: 0x4e3c70
int get_director_camera_motion_blur(ENTITY *director, float *motion_blur)
{
	ENTITY *session = fn_get_entity_parent[director->type][LIST_TYPE_DIRECTOR](director, LIST_TYPE_DIRECTOR);
	int active = 0;

	if (get_session_motion_blur_allowed(session) == 1)
	{
		int blur = ((DIRECTOR_ENTITY *)director->data)->motion_blur;

		if (blur == 1)
		{
			active = 1;
			*motion_blur = ((DIRECTOR_ENTITY *)director->data)->motion_blur_value;
		}
	}
	return active;
}

// FUNCTION: 0x4e3ce0
void start_director_camera_transition(ENTITY *director)
{
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director,
		LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

	switch (((CAMERA_ENTITY *)camera->data)->group)
	{
		case 1:
		case 2:
		case 3:
		case 7:
			set_transition_state(2);
			break;
		case 4:
		case 5:
		case 6:
			break;
	}
}
