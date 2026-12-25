/* Object 355: camera coverage zones (interpolant ranges along the track). Names after FR2's director target selector
   (check_interpolant_between_interpolant_pair, calculate_predicted_time_to_end_of_zone); the getters' names are ours. */

#include <entity.h>
#include <ent_data.h>

typedef struct
{
	char unknown[0x48];
	float length;
} TRACK_LENGTH_DATA;

extern TRACK_LENGTH_DATA *do_not_use_externd_ai_track;

float get_camera_coverage_start_interpolant(ENTITY *camera);
float get_camera_coverage_stop_interpolant(ENTITY *camera);

// FUNCTION: 0x4d3f00
int check_interpolant_between_interpolant_pair(ENTITY *camera, float interpolant, float *distance)
{
	float start;
	float stop;
	int result = 0;

	*distance = 1.0f;
	start = get_camera_coverage_start_interpolant(camera);
	stop = get_camera_coverage_stop_interpolant(camera);
	if (stop > start)
	{
		if (interpolant >= start && interpolant <= stop)
		{
			*distance = interpolant - start;
			result = 1;
		}
	}
	else if (stop < start)
	{
		if (interpolant >= start)
		{
			*distance = interpolant - start;
			result = 1;
		}
		else if (interpolant <= stop)
		{
			*distance = stop - interpolant;
			result = 1;
		}
	}
	return result;
}

// FUNCTION: 0x4d3fa0
float get_camera_coverage_start_interpolant(ENTITY *camera)
{
	return ((CAMERA_ENTITY *)camera->data)->coverage_start;
}

// FUNCTION: 0x4d3fb0
float get_camera_coverage_stop_interpolant(ENTITY *camera)
{
	return ((CAMERA_ENTITY *)camera->data)->coverage_stop;
}

// FUNCTION: 0x4d3fc0
float calculate_predicted_time_to_end_of_zone(ENTITY *camera, ENTITY *subject)
{
	float start;
	float stop;
	float distance;
	float speed;
	float time;
	float position;

	start = get_camera_coverage_start_interpolant(camera);
	stop = get_camera_coverage_stop_interpolant(camera);
	position = ((CAR_ENTITY *)subject->data)->interpolant;
	if (position < stop)
		distance = (stop - position) * do_not_use_externd_ai_track->length;
	else
		distance = (stop + 1.0f - position) * do_not_use_externd_ai_track->length;
	switch (subject->type)
	{
		case ENTITY_TYPE_CAR:
			speed = ((CAR_ENTITY *)subject->data)->speed;
			if (speed > 0.0f)
			{
				time = distance / speed;
				return time;
			}
			break;
	}
	return 0.0f;
}
