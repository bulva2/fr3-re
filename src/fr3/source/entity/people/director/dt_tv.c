/* dt_tv.c (our name): the director as a TV director. Picks the camera whose coverage zone the subject is in, and the car that is
   most interesting. set_director_tv_camera_subject and set_director_tv_camera_from_coverage_zone are FR2's names, the others
   ours. Original range 0x4e5320-0x4e5815. */

#include <stddef.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>
#include <obj3d.h>
#include <random.h>
#include <trackdb.h>

#define MAXIMUM_COVERAGE_CAMERAS 10
#define RANDOM_NUMBER() (game_random_number_seed = game_random_number_seed * 1103515245 + 12345, (game_random_number_seed >> 16) & 0x7fff)

extern char *get_3d_scene_camera_name(struct CAMERA_DATA_STRUCT *camera_data, object_3d_id_number id);
extern int compare_camera_entity_name(ENTITY *camera, char *name);
extern int check_interpolant_between_interpolant_pair(ENTITY *camera, float interpolant, float *distance);

ENTITY *get_director_car_camera(ENTITY *director, ENTITY *camera);
ENTITY *find_director_car_camera(ENTITY *director, char *name);
void set_director_tv_camera_from_coverage_zone(ENTITY *director);
ENTITY *choose_director_coverage_camera(ENTITY *director, ENTITY *subject);
int get_director_coverage_cameras(ENTITY *director, float interpolant, ENTITY **cameras, int maximum);
void set_director_tv_camera_subject(ENTITY *director);
ENTITY *get_most_interesting_car(ENTITY *director);

// FUNCTION: 0x4e5320
void set_director_tv_mode(ENTITY *director, int choose_camera, int choose_subject)
{
	int active = ((DIRECTOR_ENTITY *)director->data)->active;

	if (active == 1)
	{
		int subject_chosen;

		get_session_entity();
		subject_chosen = ((DIRECTOR_ENTITY *)director->data)->tv_choose_subject;
		if (subject_chosen == 1 && !choose_subject)
			initialise_director_subject(director);
		((DIRECTOR_ENTITY *)director->data)->tv_choose_camera = choose_camera;
		((DIRECTOR_ENTITY *)director->data)->tv_choose_subject = choose_subject;
		((DIRECTOR_ENTITY *)director->data)->tv_camera_chosen = 0;
		((DIRECTOR_ENTITY *)director->data)->depth_of_field = choose_camera;
		((DIRECTOR_ENTITY *)director->data)->heat_haze = choose_camera;
	}
}

// FUNCTION: 0x4e5380
void update_director_tv_mode(ENTITY *director)
{
	DIRECTOR_ENTITY *raw = director->data;
	int choose_subject = raw->tv_choose_subject;
	int choose_camera = raw->tv_choose_camera;

	if (choose_camera == 1)
		set_director_tv_camera_from_coverage_zone(director);
	else if (choose_subject == 1)
		set_director_tv_camera_subject(director);
}

// FUNCTION: 0x4e53b0
ENTITY *get_director_car_camera(ENTITY *director, ENTITY *camera)
{
	ENTITY *car_camera = NULL;
	struct CAMERA_DATA_STRUCT *camera_data = ((CAMERA_ENTITY *)camera->data)->camera_data;
	object_3d_id_number id = get_track_objects_id();
	char *name;

	if (!OBJECT_3D_ID_VALID(id))
	{
	}
	name = get_3d_scene_camera_name(camera_data, id);
	if (name)
		car_camera = find_director_car_camera(director, name);
	return car_camera;
}

// FUNCTION: 0x4e5420
ENTITY *find_director_car_camera(ENTITY *director, char *name)
{
	ENTITY *result = NULL;

	if (name[0] == 'C' && name[1] == 'A' && name[2] == 'R' && name[3] == '_')
	{
		char *car_name = name + 4;
		ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);
		while (camera && !result)
		{
			if (compare_camera_entity_name(camera, car_name) == 1)
				result = camera;
			camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
		}
	}
	return result;
}

// FUNCTION: 0x4e54b0
void set_director_tv_camera_from_coverage_zone(ENTITY *director)
{
	int choose_subject = ((DIRECTOR_ENTITY *)director->data)->tv_choose_subject;
	ENTITY *active_camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	float active_time = ((CAMERA_ENTITY *)active_camera->data)->current_time;
	int camera_chosen = ((DIRECTOR_ENTITY *)director->data)->tv_camera_chosen;

	if (active_time > 2.0f || !camera_chosen)
	{
		ENTITY *subject;
		ENTITY *camera;

		if (camera_chosen == 1 && choose_subject == 1)
			set_director_tv_camera_subject(director);
		subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
		camera = choose_director_coverage_camera(director, subject);
		if (camera)
		{
			((DIRECTOR_ENTITY *)director->data)->tv_camera_chosen = 1;
			set_active_camera_for_director(director, camera, 0, 0);
		}
	}
}

// FUNCTION: 0x4e5580
ENTITY *choose_director_coverage_camera(ENTITY *director, ENTITY *subject)
{
	float interpolant = ((CAR_ENTITY *)subject->data)->interpolant;
	ENTITY *result = NULL;
	ENTITY *cameras[MAXIMUM_COVERAGE_CAMERAS];
	ENTITY *active_camera;
	int number_of_cameras;
	int loop;

	for (loop = 0; loop < MAXIMUM_COVERAGE_CAMERAS; loop++)
		cameras[loop] = NULL;
	number_of_cameras = get_director_coverage_cameras(director, interpolant, cameras, MAXIMUM_COVERAGE_CAMERAS);
	active_camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
	for (loop = 0; loop < number_of_cameras; loop++)
	{
		if (cameras[loop] == active_camera)
		{
			result = cameras[loop];
			break;
		}
	}
	if (!result)
	{
		if (number_of_cameras > 0)
			result = cameras[RANDOM_NUMBER() % number_of_cameras];
		if (!result)
			result = active_camera;
	}
	return result;
}

// FUNCTION: 0x4e5650
int get_director_coverage_cameras(ENTITY *director, float interpolant, ENTITY **cameras, int maximum)
{
	int number_of_cameras = 0;
	ENTITY *camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA](director, LIST_TYPE_DIRECTOR_CAMERA);

	while (camera)
	{
		int type = ((CAMERA_ENTITY *)camera->data)->group;

		if (type == 14 || type == 15)
		{
			float distance;

			if (number_of_cameras < maximum && check_interpolant_between_interpolant_pair(camera, interpolant, &distance) == 1)
			{
				ENTITY *car_camera = get_director_car_camera(director, camera);

				if (car_camera)
					camera = car_camera;
				cameras[number_of_cameras] = camera;
				number_of_cameras++;
			}
		}
		camera = fn_get_entity_child_succ[camera->type][LIST_TYPE_DIRECTOR_CAMERA](camera, LIST_TYPE_DIRECTOR_CAMERA);
	}
	return number_of_cameras;
}

// FUNCTION: 0x4e5700
void set_director_tv_camera_subject(ENTITY *director)
{
	ENTITY *subject = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
	float time = ((DIRECTOR_ENTITY *)director->data)->subject_time;

	if (time > 7.0f)
	{
		ENTITY *car = get_most_interesting_car(director);

		if (car != subject)
		{
			int choose_camera = ((DIRECTOR_ENTITY *)director->data)->tv_choose_camera;

			if (choose_camera == 1)
			{
				ENTITY *active_camera = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director, LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);

				if (choose_director_coverage_camera(director, car) != active_camera)
					set_director_subject(director, car);
			}
			else
				set_director_subject(director, car);
		}
	}
}

// FUNCTION: 0x4e57a0
ENTITY *get_most_interesting_car(ENTITY *director)
{
	ENTITY *result = NULL;
	int highest_interest = 0;
	ENTITY *session = get_session_entity();
	ENTITY *car = fn_get_entity_first_child[session->type][LIST_TYPE_SESSION_CAR](session, LIST_TYPE_SESSION_CAR);

	while (car)
	{
		int interest = ((DIRECTOR_ENTITY *)director->data)->behaviour_interest[((CAR_ENTITY *)car->data)->behaviour_type];

		if (interest > highest_interest)
		{
			highest_interest = interest;
			result = car;
		}
		car = fn_get_entity_child_succ[car->type][LIST_TYPE_SESSION_CAR](car, LIST_TYPE_SESSION_CAR);
	}
	return result;
}
