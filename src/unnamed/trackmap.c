/* The map of the track that is drawn over the race, with a dot for each car. The file name is ours; set_track_map_track_texture,
   set_track_map_object_texture and draw_track_map_overlay are FR2's names (which had one file for the map), the others are ours.
   Original range 0x52f5b0-0x52fd6f. */

#include <stddef.h>
#include <ai_track.h>
#include <colour.h>
#include <entity.h>
#include <ent_data.h>
#include <app3d.h>
#include <gameflow.h>
#include <screen.h>
#include <vector.h>
#include <line.h>
#include <trackmap.h>

#define MAXIMUM_TRACK_MAP_POINTS 128
#define MAXIMUM_LINE_POINTS 48
#define TRACK_MAP_LENGTH 13.2f
#define TRACK_MAP_SIZE 100.0f
#define TRACK_MAP_SCALE 0.075f
#define TRACK_MAP_WIDTH 8.0f
#define START_LINE_SIZE 6.0f
#define CAR_SIZE 5.0f
#define PLAYER_SIZE 6.0f
#define TRACK_MAP_ALPHA 0xb4

#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* a position on a screen of 640 by 480 */
#define SCREEN_X(x) ((x) * track_map_screen_width / 640.0f)
#define SCREEN_Y(y) ((y) * track_map_screen_height / 480.0f)

extern RGB_COLOUR hud_col_red;
extern RGB_COLOUR hud_col_white;
extern RGB_COLOUR hud_col_blue;

extern float vector_xz_range(VECTOR *a, VECTOR *b);
extern int get_gameflow_number_of_players(void);
extern void draw_texture_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, void *texture);

void get_track_map_extents(float *min_x, float *min_y, float *max_x, float *max_y, float scale, int num_vecs, int step);
void draw_track_map_object(ENTITY *en, float size, RGB_COLOUR colour);

int track_map_initialised = 0;
int track_map_number_of_points = 0;
float track_map_start_x1 = 0.0f;
float track_map_start_x2 = 0.0f;
float track_map_start_y1 = 0.0f;
float track_map_start_y2 = 0.0f;
float track_map_centre_x = 0.0f;
float track_map_centre_y = 0.0f;
float track_map_x = 0.0f;
float track_map_y = 0.0f;
float track_map_screen_width = 0.0f;
float track_map_screen_height = 0.0f;
float track_map_scale = 0.0f;
TEXTURE *track_map_track_texture = NULL;
TEXTURE *track_map_object_texture = NULL;

VECTOR track_map_point_data[MAXIMUM_TRACK_MAP_POINTS];

// FUNCTION: 0x52f5b0
void initialise_track_map(float x, float y)
{
	float point_x;
	float min_x;
	float point_y;
	int num_vecs;
	float range_x;
	float min_y;
	VECTOR second;
	float max_y;
	float scale;
	float range_y;
	int step;
	VECTOR first;
	float vertex[2];
	float max_x;
	float width;
	int more;
	float start_width;

	track_map_screen_width = (float)get_screen_width(main_screen);
	track_map_screen_height = (float)get_screen_height(main_screen);
	track_map_x = x;
	track_map_y = y;
	first.x = do_not_use_externd_ai_track->positions[0].x;
	first.y = do_not_use_externd_ai_track->positions[0].y;
	first.z = do_not_use_externd_ai_track->positions[0].z;
	first.w = do_not_use_externd_ai_track->positions[0].w;
	second.x = do_not_use_externd_ai_track->positions[1].x;
	second.y = do_not_use_externd_ai_track->positions[1].y;
	second.z = do_not_use_externd_ai_track->positions[1].z;
	second.w = do_not_use_externd_ai_track->positions[1].w;
	track_map_scale = vector_xz_range(&first, &second);
	track_map_scale = TRACK_MAP_LENGTH / track_map_scale;
	num_vecs = do_not_use_externd_ai_track->num_vecs;
	step = num_vecs / (MAXIMUM_TRACK_MAP_POINTS - 1) + 1;
	get_track_map_extents(&min_x, &min_y, &max_x, &max_y, track_map_scale, num_vecs, step);
	range_x = max_x - min_x;
	range_y = max_y - min_y;
	track_map_scale = TRACK_MAP_SIZE / MAX(range_x, range_y) * track_map_scale;
	get_track_map_extents(&min_x, &min_y, &max_x, &max_y, track_map_scale, num_vecs, step);
	track_map_centre_x = (max_x - min_x) * 0.5f + min_x;
	track_map_centre_y = (max_y - min_y) * 0.5f + min_y;
	scale = track_map_scale * TRACK_MAP_SCALE;
	width = track_map_screen_width * TRACK_MAP_WIDTH;
	width /= 640.0f;
	more = 1;
	for (track_map_number_of_points = 0; more; track_map_number_of_points++)
	{
		float *p;
		int index = step * track_map_number_of_points;
		float minus_scale;

		if (index >= num_vecs)
		{
			index = 0;
			more = 0;
		}
		p = vertex;
		vertex[0] = do_not_use_externd_ai_track->positions[index].x;
		vertex[1] = do_not_use_externd_ai_track->positions[index].z;
		point_x = p[0] * scale;
		minus_scale = -scale;
		point_y = minus_scale * p[1];
		point_x += x;
		point_y += y;
		point_x -= track_map_centre_x;
		point_y -= track_map_centre_y;
		point_x = SCREEN_X(point_x);
		point_y = SCREEN_Y(point_y);
		track_map_point_data[track_map_number_of_points].x = point_x;
		track_map_point_data[track_map_number_of_points].y = point_y;
		track_map_point_data[track_map_number_of_points].z = width;
		track_map_point_data[track_map_number_of_points].w = 1.0f;
	}
	point_x = track_map_point_data[0].x;
	point_y = track_map_point_data[0].y;
	start_width = SCREEN_X(START_LINE_SIZE);
	track_map_start_x1 = point_x - start_width;
	track_map_start_y1 = point_y - SCREEN_Y(START_LINE_SIZE);
	track_map_start_x2 = point_x + start_width;
	track_map_start_y2 = point_y + SCREEN_Y(START_LINE_SIZE);
	track_map_initialised = 1;
}

/* The smallest and largest position of the track's points on the map. Source uncertain: the vertex goes through pointers here and in
   initialise_track_map, only so its stack slots match (FR2 has two address-taken floats, ox and oy, in draw_track_map_overlay). */
// FUNCTION: 0x52f8c0
void get_track_map_extents(float *min_x, float *min_y, float *max_x, float *max_y, float scale, int num_vecs, int step)
{
	int index;
	float largest_y;
	float smallest_y;
	int more;
	VECTOR *position;
	float map_scale;
	int first;
	float vertex_z;
	int loop;
	float x;
	float smallest_x = 0.0f;
	float largest_x;

	smallest_y = 0.0f;
	largest_x = 0.0f;
	largest_y = 0.0f;
	map_scale = scale * TRACK_MAP_SCALE;
	more = 1;
	first = 1;
	for (loop = 0; more; loop++)
	{
		float minus_scale;
		float *px;
		float *pz;
		float vertex_x;
		float y;

		index = step * loop;
		if (index >= num_vecs)
		{
			index = 0;
			more = 0;
		}
		position = &do_not_use_externd_ai_track->positions[index];
		px = &vertex_x;
		pz = &vertex_z;
		vertex_x = position->x;
		vertex_z = position->z;
		x = *px * map_scale;
		minus_scale = -map_scale;
		y = minus_scale * *pz;
		if (first)
		{
			smallest_x = x;
			largest_x = x;
			smallest_y = y;
			largest_y = y;
			first = 0;
			loop++;
		}
		if (x < smallest_x)
			smallest_x = x;
		else if (x > largest_x)
			largest_x = x;
		if (y < smallest_y)
			smallest_y = y;
		else if (y > largest_y)
			largest_y = y;
	}
	*min_x = smallest_x;
	*min_y = smallest_y;
	*max_x = largest_x;
	*max_y = largest_y;
}

// FUNCTION: 0x52f9c0
void set_track_map_position(float x, float y)
{
	float start_x;
	float old_x;
	float start_y;
	float old_y;
	float new_x = SCREEN_X(x);
	int loop;
	float new_y = SCREEN_Y(y);

	old_x = SCREEN_X(track_map_x);
	old_y = SCREEN_Y(track_map_y);
	for (loop = 0; loop < track_map_number_of_points; loop++)
	{
		track_map_point_data[loop].x = track_map_point_data[loop].x - old_x + new_x;
		track_map_point_data[loop].y = track_map_point_data[loop].y - old_y + new_y;
	}
	start_x = track_map_point_data[0].x;
	start_y = track_map_point_data[0].y;
	track_map_start_x1 = start_x - SCREEN_X(START_LINE_SIZE);
	track_map_start_y1 = start_y - SCREEN_Y(START_LINE_SIZE);
	track_map_start_x2 = start_x + SCREEN_X(START_LINE_SIZE);
	track_map_start_y2 = start_y + SCREEN_Y(START_LINE_SIZE);
	track_map_x = x;
	track_map_y = y;
}

// FUNCTION: 0x52fb00
void deinitialise_track_map(void)
{
	track_map_initialised = 0;
}

// FUNCTION: 0x52fb10
void set_track_map_track_texture(TEXTURE *texture)
{
	track_map_track_texture = texture;
}

// FUNCTION: 0x52fb20
void set_track_map_object_texture(TEXTURE *texture)
{
	track_map_object_texture = texture;
}

// FUNCTION: 0x52fb30
void draw_track_map_overlay(ENTITY *car_en)
{
	ENTITY *session_en;
	ENTITY *en;
	RGB_COLOUR colour;
	int start_index;

	if (!do_not_use_externd_ai_track)
		return;
	session_en = get_session_entity();
	if (!session_en)
		return;
	if (get_gameflow_number_of_players() != 1)
		return;
	start_index = 0;
	while (start_index < track_map_number_of_points - 1)
	{
		int number_of_points = track_map_number_of_points - start_index;

		if (number_of_points > MAXIMUM_LINE_POINTS)
			number_of_points = MAXIMUM_LINE_POINTS - 1;
		draw_textured_thick_poly_line(number_of_points, &track_map_point_data[start_index], sys_col_white, track_map_track_texture);
		start_index += number_of_points - 1;
	}
	colour = hud_col_white;
	colour.a = TRACK_MAP_ALPHA;
	draw_texture_rectangle(track_map_start_x1, track_map_start_y1, track_map_start_x2, track_map_start_y2, colour, track_map_object_texture);
	en = fn_get_entity_first_child[session_en->type][LIST_TYPE_SESSION_CAR](session_en, LIST_TYPE_SESSION_CAR);
	while (en)
	{
		CAR_ENTITY *raw = en->data;
		OBJECT_3D_INSTANCE *instance = raw->instance;
		int data_1f4 = raw->finished_flag;

		if (en != car_en && data_1f4 != -2 && instance->visible)
			draw_track_map_object(en, CAR_SIZE, hud_col_blue);
		en = fn_get_entity_child_succ[en->type][LIST_TYPE_SESSION_CAR](en, LIST_TYPE_SESSION_CAR);
	}
	draw_track_map_object(car_en, PLAYER_SIZE, hud_col_red);
}

// FUNCTION: 0x52fc80
void draw_track_map_object(ENTITY *en, float size, RGB_COLOUR colour)
{
	VECTOR position;
	float x;
	float y;
	float x1;
	float y1;
	float x2;
	float y2;
	RGB_COLOUR object_colour;
	CAR_ENTITY *raw = en->data;
	float scale = track_map_scale * TRACK_MAP_SCALE;

	position = raw->viewpoint.position;
	x = position.x * scale;
	y = -scale * position.z;
	x += track_map_x;
	y += track_map_y;
	x -= track_map_centre_x;
	y -= track_map_centre_y;
	x1 = SCREEN_X(x - size);
	y1 = SCREEN_Y(y - size);
	x2 = SCREEN_X(x + size);
	y2 = SCREEN_Y(y + size);
	object_colour = colour;
	object_colour.a = TRACK_MAP_ALPHA;
	draw_texture_rectangle(x1, y1, x2, y2, object_colour, track_map_object_texture);
}
