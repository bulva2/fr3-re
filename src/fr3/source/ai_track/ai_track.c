/* \fr3\source\ai_track\ai_track.c: the racing line, centre line, pit lane and garage line of the track being raced on.
   Names are FR2's where it has them. Original range 0x527c10-0x52a648. */

#include <stddef.h>
#include <string.h>
#include <math.h>
#include <safemem.h>
#include <safestr.h>
#include <gamepool.h>
#include <debug.h>
#include <files.h>
#include <file_tag.h>
#include <vector.h>
#include <ai_track.h>

#define GAME_POOL_TRACK 2
#define MAX_FILENAME_LENGTH 256
#define PI 3.14159265358979323846
#define MAXIMUM_FLOAT 3.4028235e38f
#define MIN(x, y) ((x) < (y) ? (x) : (y))
#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define SIGN(x) ((x) >= 0.0f ? 1.0f : -1.0f)

#define VECTOR_COPY(result, v) \
	((result).x = (v).x, (result).y = (v).y, (result).z = (v).z, (result).w = (v).w)
#define VECTOR_SCALE(result, v, scale) \
	((result).x = (v).x * (scale), (result).y = (v).y * (scale), (result).z = (v).z * (scale), (result).w = (v).w * (scale))
#define VECTOR_ADD(result, v) \
	((result).x += (v).x, (result).y += (v).y, (result).z += (v).z, (result).w += (v).w)
#define VECTOR_SUBTRACT(result, a, b) \
	((result).x = (a).x - (b).x, (result).y = (a).y - (b).y, (result).z = (a).z - (b).z, (result).w = (a).w - (b).w)

/* a point beside a vertex of the centre line */
#define OFFSET_POSITION(p, index, offset) \
	VECTOR_SCALE(p, do_not_use_externd_ai_track->normals[index], offset); \
	VECTOR_ADD(p, do_not_use_externd_ai_track->positions[index])

extern float normalise_interpolant(float interpolant);
extern void get_spline_indices_from_base_index(int *indices, int max_index);
extern void get_1d_float_from_catmull_rom_spline(float *value, float p1, float p2, float p3, float p4, float u);
extern void get_3d_vector_from_catmull_rom_spline(VECTOR *vertex, VECTOR *p1, VECTOR *p2, VECTOR *p3, VECTOR *p4, float u);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern float vector_xz_range(VECTOR *a, VECTOR *b);
extern float vector_xyz_sqr_range(VECTOR *a, VECTOR *b);
extern int get_2d_distance_and_intercept_of_point_and_line(VECTOR *a, VECTOR *b, VECTOR *point, VECTOR *intercept, float *distance);
extern void rotate_vector_in_xz_plane(VECTOR *vector, float angle);
extern int get_3d_ground_elevation(VECTOR position, int unused, float *height, VECTOR *normal, void *ground_cache);

void calculate_attitude_corrected_widths_and_camber(void);

AI_TRACK *do_not_use_externd_ai_track;

// FUNCTION: 0x527c10
AI_TRACK *tr_create_ai_track(void)
{
	AI_TRACK *track = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), sizeof(AI_TRACK), 0);

	memset(track, 0, sizeof(AI_TRACK));
	return track;
}

// FUNCTION: 0x527c40
void tr_destroy_ai_track(AI_TRACK *track)
{
	if (track->positions)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->positions);
	if (track->normals)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->normals);
	if (track->tangents)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->tangents);
	if (track->interpolants)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->interpolants);
	if (track->widths)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->widths);
	if (track->racing_line_offsets)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->racing_line_offsets);
	if (track->radii)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->radii);
	if (track->cambers)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->cambers);
	if (track->pitlane_positions)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->pitlane_positions);
	if (track->pitlane_interpolants)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->pitlane_interpolants);
	if (track->garage_line_positions)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->garage_line_positions);
	if (track->garage_line_interpolants)
		safe_free(get_game_memory_pool(GAME_POOL_TRACK), track->garage_line_interpolants);
	safe_free(get_game_memory_pool(GAME_POOL_TRACK), track);
}

// FUNCTION: 0x527d90
int ai_track_load_header(TAG_MEMORY_FILE *tag_file_ptr, AI_TRACK *current_track)
{
	int next_tag;
	char buffer[MAX_FILENAME_LENGTH];

	next_tag = check_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
	while (next_tag != FILE_TAG_TRACK_TOOL_DATA)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_TRACK_TOOL_HEADER:
				break;
			case FILE_TAG_TRACK_TOOL_CREATION_DATE:
			case FILE_TAG_TRACK_TOOL_SCENE_NAME:
				get_next_file_string(tag_file_ptr, buffer, MAX_FILENAME_LENGTH);
				break;
			case FILE_TAG_TRACK_TOOL_TIMESTAMP:
				get_next_file_int(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_VERSION_NUMBER:
				get_next_file_int(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_REVERSE_FLAG:
				current_track->direction = get_next_file_int(tag_file_ptr) * -2 + 1;
				break;
			case FILE_TAG_TRACK_TOOL_TOLERANCE:
				get_next_file_float(tag_file_ptr);
				break;
			default:
#line 211 "\fr3\source\ai_track\ai_track.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("AI_TRACK: load header encountered an unknown data file tag %d", tag);
				break;
		}
		next_tag = check_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
	}
	return 1;
}

// FUNCTION: 0x527e90
int ai_track_load_data(TAG_MEMORY_FILE *tag_file_ptr, AI_TRACK *current_track)
{
	VECTOR normal;
	int i;
	int eof = 0;

	normal.x = 0.0f;
	normal.y = 1.0f;
	normal.z = 0.0f;
	normal.w = 0.0f;
	while (!eof)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			float value;
			float elevation;

			case FILE_TAG_TRACK_TOOL_DATA:
				break;
			case FILE_TAG_TRACK_TOOL_NUM_RACING_LINE_POINTS:
				current_track->num_vecs = get_next_file_int(tag_file_ptr);
				current_track->positions = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(VECTOR), 0);
				memset(current_track->positions, 0, current_track->num_vecs * sizeof(VECTOR));
				current_track->normals = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(VECTOR), 0);
				memset(current_track->normals, 0, current_track->num_vecs * sizeof(VECTOR));
				current_track->tangents = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(VECTOR), 0);
				memset(current_track->tangents, 0, current_track->num_vecs * sizeof(VECTOR));
				current_track->widths = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(float), 0);
				memset(current_track->widths, 0, current_track->num_vecs * sizeof(float));
				current_track->racing_line_offsets = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(float), 0);
				memset(current_track->racing_line_offsets, 0, current_track->num_vecs * sizeof(float));
				current_track->interpolants = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(float), 0);
				memset(current_track->interpolants, 0, current_track->num_vecs * sizeof(float));
				current_track->radii = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(float), 0);
				memset(current_track->radii, 0, current_track->num_vecs * sizeof(float));
				current_track->cambers = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_vecs * sizeof(float), 0);
				memset(current_track->cambers, 0, current_track->num_vecs * sizeof(float));
				break;
			case FILE_TAG_TRACK_TOOL_NUM_PITLANE_POINTS:
				current_track->num_pitlane_vecs = get_next_file_int(tag_file_ptr);
				current_track->pitlane_positions = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_pitlane_vecs * sizeof(VECTOR), 0);
				memset(current_track->pitlane_positions, 0, current_track->num_pitlane_vecs * sizeof(VECTOR));
				current_track->pitlane_interpolants = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_pitlane_vecs * sizeof(float), 0);
				memset(current_track->pitlane_interpolants, 0, current_track->num_pitlane_vecs * sizeof(float));
				break;
			case FILE_TAG_TRACK_TOOL_NUM_GARAGE_LINE_POINTS:
				current_track->num_garage_line_vecs = get_next_file_int(tag_file_ptr);
				current_track->garage_line_positions = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_garage_line_vecs * sizeof(VECTOR), 0);
				memset(current_track->garage_line_positions, 0, current_track->num_garage_line_vecs * sizeof(VECTOR));
				current_track->garage_line_interpolants = safe_malloc_aligned_memory(get_game_memory_pool(GAME_POOL_TRACK), current_track->num_garage_line_vecs * sizeof(float), 0);
				memset(current_track->garage_line_interpolants, 0, current_track->num_garage_line_vecs * sizeof(float));
				break;
			case FILE_TAG_TRACK_TOOL_RACING_LINE_LENGTH:
				current_track->length = get_next_file_float(tag_file_ptr);
				current_track->one_over_length = 1.0f / current_track->length;
				break;
			case FILE_TAG_TRACK_TOOL_PITLANE_LENGTH:
				current_track->pitlane_length = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_LINE_LENGTH:
				current_track->garage_line_length = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_PIT_SPEED_LIMIT:
				current_track->pit_speed_limit = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_AI_PIT_START_INTERPOLANT:
				current_track->ai_pit_start_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_AI_PIT_END_INTERPOLANT:
				current_track->ai_pit_end_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_AI_QUERY_INTERPOLANT:
				current_track->ai_query_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_PLAYER_PIT_END_INTERPOLANT:
				current_track->player_pit_end_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_STOP_INTERPOLANT:
				current_track->garage_stop_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_SPEED_LIMIT_ZONE_INTERPOLANT:
				current_track->speed_limit_zone_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_START_INTERPOLANT:
				current_track->garage_start_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_END_INTERPOLANT:
				current_track->garage_end_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_WIDTH:
				current_track->garage_width = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_TRACK_EDGE_MODIFIER:
				current_track->track_edge_modifier = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_FLYING_LAP_START_INTERPOLANT:
				current_track->flying_lap_start_interpolant = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_PIT_SPHERE_POSITION:
				value = get_next_file_float(tag_file_ptr);
				current_track->pit_sphere_position.x = value;
				value = get_next_file_float(tag_file_ptr);
				current_track->pit_sphere_position.y = value;
				value = get_next_file_float(tag_file_ptr);
				current_track->pit_sphere_position.z = value;
				break;
			case FILE_TAG_TRACK_TOOL_RACING_LINE_POINTS_START:
				for (i = 0; i < current_track->num_vecs; i++)
				{
					value = get_next_file_float(tag_file_ptr);
					current_track->positions[i].x = value;
					get_next_file_float(tag_file_ptr);
					value = get_next_file_float(tag_file_ptr);
					current_track->positions[i].z = value;
					get_3d_ground_elevation(current_track->positions[i], 0, &elevation, &normal, NULL);
					current_track->positions[i].y = elevation;
					value = get_next_file_float(tag_file_ptr);
					current_track->normals[i].x = value;
					value = get_next_file_float(tag_file_ptr);
					current_track->normals[i].y = value;
					value = get_next_file_float(tag_file_ptr);
					current_track->normals[i].z = value;
					vector_xyz_normalise_function(&current_track->normals[i], &current_track->normals[i]);
					value = get_next_file_float(tag_file_ptr);
					current_track->tangents[i].x = value;
					value = get_next_file_float(tag_file_ptr);
					current_track->tangents[i].y = value;
					value = get_next_file_float(tag_file_ptr);
					current_track->tangents[i].z = value;
					vector_xyz_normalise_function(&current_track->tangents[i], &current_track->tangents[i]);
					current_track->widths[i] = get_next_file_float(tag_file_ptr);
					current_track->racing_line_offsets[i] = get_next_file_float(tag_file_ptr);
					current_track->radii[i] = get_next_file_float(tag_file_ptr);
				}
				get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
				break;
			case FILE_TAG_TRACK_TOOL_PITLANE_POINTS_START:
				for (i = 0; i < current_track->num_pitlane_vecs; i++)
				{
					value = get_next_file_float(tag_file_ptr);
					current_track->pitlane_positions[i].x = value;
					get_next_file_float(tag_file_ptr);
					value = get_next_file_float(tag_file_ptr);
					current_track->pitlane_positions[i].z = value;
					get_3d_ground_elevation(current_track->pitlane_positions[i], 0, &elevation, &normal, NULL);
					current_track->pitlane_positions[i].y = elevation;
				}
				get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
				break;
			case FILE_TAG_TRACK_TOOL_GARAGE_LINE_POINTS_START:
				for (i = 0; i < current_track->num_garage_line_vecs; i++)
				{
					value = get_next_file_float(tag_file_ptr);
					current_track->garage_line_positions[i].x = value;
					get_next_file_float(tag_file_ptr);
					value = get_next_file_float(tag_file_ptr);
					current_track->garage_line_positions[i].z = value;
					get_3d_ground_elevation(current_track->garage_line_positions[i], 0, &elevation, &normal, NULL);
					current_track->garage_line_positions[i].y = elevation;
				}
				get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
				break;
			case FILE_TAG_TRACK_TOOL_PIT_SPHERE_RADIUS:
				current_track->pit_sphere_radius = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_END:
				close_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), tag_file_ptr);
				eof = 1;
				break;
			default:
#line 581 "\fr3\source\ai_track\ai_track.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("AI_TRACK: load data encountered an unknown data file tag %d", tag);
				break;
		}
	}
	current_track->vertex_spacing = current_track->length / (float)current_track->num_vecs;
	current_track->number_of_vertices = (float)current_track->num_vecs;
	for (i = 0; i < current_track->num_vecs; i++)
		current_track->interpolants[i] = 1.0f / (float)current_track->num_vecs * (float)i;
	return 1;
}

// FUNCTION: 0x528640
void load_ai_track(char *track_name)
{
	AI_TRACK *current_track;
	TAG_MEMORY_FILE *tag_file_ptr;
	char filename[MAX_FILENAME_LENGTH];
	char filename_with_extension[MAX_FILENAME_LENGTH];

	safe_strcpy(filename, MAX_FILENAME_LENGTH, "TRACKS\\");
	safe_strcat(filename, MAX_FILENAME_LENGTH, track_name);
	current_track = tr_create_ai_track();
	safe_strcpy(filename_with_extension, MAX_FILENAME_LENGTH, "data\\ascii\\");
	safe_strcat(filename_with_extension, MAX_FILENAME_LENGTH, filename);
	safe_strcat(filename_with_extension, MAX_FILENAME_LENGTH, ".dat");
	if (!file_exists(filename_with_extension))
		safe_strcpy(filename, MAX_FILENAME_LENGTH, "ai_dflt");
	tag_file_ptr = load_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), filename, TAG_FILE_ASCII, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	ai_track_load_header(tag_file_ptr, current_track);
	ai_track_load_data(tag_file_ptr, current_track);
	current_track->radii[current_track->num_vecs - 1] = current_track->radii[0];
	do_not_use_externd_ai_track = current_track;
	calculate_attitude_corrected_widths_and_camber();
}

// FUNCTION: 0x528740
void unload_ai_track(void)
{
	tr_destroy_ai_track(do_not_use_externd_ai_track);
}

// FUNCTION: 0x528750
int calc_current_vertex(float interpolant, int start_vertex)
{
	int first_vertex = 0;
	int last_vertex = do_not_use_externd_ai_track->num_vecs - 1;

	if (interpolant >= do_not_use_externd_ai_track->interpolants[last_vertex])
		return last_vertex;
	while (1)
	{
		int current_vertex = (first_vertex + last_vertex) >> 1;
		int next_vertex = current_vertex + 1;

		if (interpolant < do_not_use_externd_ai_track->interpolants[current_vertex])
			last_vertex = current_vertex;
		else if (interpolant >= do_not_use_externd_ai_track->interpolants[next_vertex])
			first_vertex = current_vertex;
		else
			return current_vertex;
	}
}

// FUNCTION: 0x5287d0
int calc_current_pit_vertex(float interpolant, int start_vertex)
{
	int found = 0;
	int next_vertex;
	int current_vertex = start_vertex;

	while (current_vertex >= do_not_use_externd_ai_track->num_pitlane_vecs)
		current_vertex -= do_not_use_externd_ai_track->num_pitlane_vecs;
	next_vertex = current_vertex + 1;
	while (next_vertex >= do_not_use_externd_ai_track->num_pitlane_vecs)
		next_vertex -= do_not_use_externd_ai_track->num_pitlane_vecs;
	while ((interpolant < do_not_use_externd_ai_track->pitlane_interpolants[current_vertex] || interpolant > do_not_use_externd_ai_track->pitlane_interpolants[next_vertex]) && !found)
	{
		if (interpolant >= do_not_use_externd_ai_track->pitlane_interpolants[do_not_use_externd_ai_track->num_pitlane_vecs - 1])
		{
			found = 1;
			current_vertex = do_not_use_externd_ai_track->num_pitlane_vecs - 1;
		}
		else
		{
			current_vertex = next_vertex;
			next_vertex++;
			if (next_vertex >= do_not_use_externd_ai_track->num_pitlane_vecs)
				next_vertex -= do_not_use_externd_ai_track->num_pitlane_vecs;
		}
	}
	return current_vertex;
}

/* wraps next_vertex at num_vecs, not at num_garage_line_vecs, like the original */
// FUNCTION: 0x528890
int calc_current_garage_line_vertex(float interpolant, int start_vertex)
{
	int found = 0;
	int next_vertex;
	int current_vertex = start_vertex;

	while (current_vertex >= do_not_use_externd_ai_track->num_garage_line_vecs)
		current_vertex -= do_not_use_externd_ai_track->num_garage_line_vecs;
	next_vertex = current_vertex + 1;
	while (next_vertex >= do_not_use_externd_ai_track->num_garage_line_vecs)
		next_vertex -= do_not_use_externd_ai_track->num_garage_line_vecs;
	while ((interpolant < do_not_use_externd_ai_track->garage_line_interpolants[current_vertex] || interpolant > do_not_use_externd_ai_track->garage_line_interpolants[next_vertex]) && !found)
	{
		if (interpolant >= do_not_use_externd_ai_track->garage_line_interpolants[do_not_use_externd_ai_track->num_garage_line_vecs - 1])
		{
			current_vertex = do_not_use_externd_ai_track->num_garage_line_vecs - 1;
			found = 1;
		}
		else
		{
			current_vertex = next_vertex;
			next_vertex++;
			if (next_vertex >= do_not_use_externd_ai_track->num_vecs)
				next_vertex -= do_not_use_externd_ai_track->num_vecs;
		}
	}
	return current_vertex;
}

// FUNCTION: 0x528950
void get_position_on_racing_line_from_param(float param, int start_vertex, VECTOR *position)
{
	VECTOR p1;
	VECTOR p2;
	VECTOR p3;
	VECTOR p4;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	OFFSET_POSITION(p1, indices[0], do_not_use_externd_ai_track->racing_line_offsets[indices[0]]);
	OFFSET_POSITION(p2, indices[1], do_not_use_externd_ai_track->racing_line_offsets[indices[1]]);
	OFFSET_POSITION(p3, indices[2], do_not_use_externd_ai_track->racing_line_offsets[indices[2]]);
	OFFSET_POSITION(p4, indices[3], do_not_use_externd_ai_track->racing_line_offsets[indices[3]]);
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, &p1, &p2, &p3, &p4, interpolant);
}

// FUNCTION: 0x528bd0
void get_position_with_offset_on_racing_line(float param, int start_vertex, float offset, VECTOR *position, int limiting_flag)
{
	VECTOR p1;
	VECTOR p2;
	VECTOR p3;
	VECTOR p4;
	float target_offset;
	float offset_limit;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	if (limiting_flag)
		offset_limit = do_not_use_externd_ai_track->widths[start_vertex] * 0.5f - 1.0f;
	else
		offset_limit = 50.0f;
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[0]] + offset;
	target_offset = CLAMP(target_offset, -offset_limit, offset_limit);
	OFFSET_POSITION(p1, indices[0], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[1]] + offset;
	target_offset = CLAMP(target_offset, -offset_limit, offset_limit);
	OFFSET_POSITION(p2, indices[1], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[2]] + offset;
	target_offset = CLAMP(target_offset, -offset_limit, offset_limit);
	OFFSET_POSITION(p3, indices[2], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[3]] + offset;
	target_offset = CLAMP(target_offset, -offset_limit, offset_limit);
	OFFSET_POSITION(p4, indices[3], target_offset);
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, &p1, &p2, &p3, &p4, interpolant);
}

// FUNCTION: 0x528fc0
void get_unconstrained_position_with_offset_on_racing_line(float param, int start_vertex, float offset, VECTOR *position)
{
	VECTOR p1;
	VECTOR p2;
	VECTOR p3;
	VECTOR p4;
	float target_offset;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[0]] + offset;
	OFFSET_POSITION(p1, indices[0], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[1]] + offset;
	OFFSET_POSITION(p2, indices[1], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[2]] + offset;
	OFFSET_POSITION(p3, indices[2], target_offset);
	target_offset = do_not_use_externd_ai_track->racing_line_offsets[indices[3]] + offset;
	OFFSET_POSITION(p4, indices[3], target_offset);
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, &p1, &p2, &p3, &p4, interpolant);
}

// FUNCTION: 0x5291f0
void get_tangent_on_racing_line_at_param(float param, int start_vertex, VECTOR *tangent)
{
	VECTOR p1;
	VECTOR p2;
	VECTOR p3;
	VECTOR p4;
	VECTOR pos1;
	VECTOR pos2;
	float tangent_size;
	float interpolant;
	int indices[4];

	tangent_size = MAX(do_not_use_externd_ai_track->one_over_length * 5.0f, 0.001f);
	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	OFFSET_POSITION(p1, indices[0], do_not_use_externd_ai_track->racing_line_offsets[indices[0]]);
	OFFSET_POSITION(p2, indices[1], do_not_use_externd_ai_track->racing_line_offsets[indices[1]]);
	OFFSET_POSITION(p3, indices[2], do_not_use_externd_ai_track->racing_line_offsets[indices[2]]);
	OFFSET_POSITION(p4, indices[3], do_not_use_externd_ai_track->racing_line_offsets[indices[3]]);
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	if (interpolant < 1.0f - tangent_size)
	{
		get_3d_vector_from_catmull_rom_spline(&pos1, &p1, &p2, &p3, &p4, interpolant);
		get_3d_vector_from_catmull_rom_spline(&pos2, &p1, &p2, &p3, &p4, interpolant + tangent_size);
		VECTOR_SUBTRACT(*tangent, pos2, pos1);
	}
	else
	{
		get_3d_vector_from_catmull_rom_spline(&pos1, &p1, &p2, &p3, &p4, 1.0f - tangent_size);
		get_3d_vector_from_catmull_rom_spline(&pos2, &p1, &p2, &p3, &p4, 1.0f);
		VECTOR_SUBTRACT(*tangent, pos2, pos1);
	}
	vector_xyz_safe_normalise_function(tangent, tangent);
}

// FUNCTION: 0x5295d0
void get_normal_on_racing_line_at_param(float param, int start_vertex, VECTOR *normal)
{
	float x;
	float y;
	float z;

	get_tangent_on_racing_line_at_param(param, start_vertex, normal);
	x = normal->x;
	y = normal->y;
	z = normal->z;
	normal->z = -x;
	normal->x = z;
	normal->y = y;
	normal->w = 0.0f;
}

// FUNCTION: 0x529620
void get_position_on_centre_line_from_param(float param, int start_vertex, VECTOR *position)
{
	VECTOR *p1;
	VECTOR *p2;
	VECTOR *p3;
	VECTOR *p4;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	p1 = &do_not_use_externd_ai_track->positions[indices[0]];
	p2 = &do_not_use_externd_ai_track->positions[indices[1]];
	p3 = &do_not_use_externd_ai_track->positions[indices[2]];
	p4 = &do_not_use_externd_ai_track->positions[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, p1, p2, p3, p4, interpolant);
}

// FUNCTION: 0x5296c0
void get_position_with_offset_on_centre_line(float param, int start_vertex, float offset, VECTOR *position)
{
	VECTOR p1;
	VECTOR p2;
	VECTOR p3;
	VECTOR p4;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	OFFSET_POSITION(p1, indices[0], offset);
	OFFSET_POSITION(p2, indices[1], offset);
	OFFSET_POSITION(p3, indices[2], offset);
	OFFSET_POSITION(p4, indices[3], offset);
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, &p1, &p2, &p3, &p4, interpolant);
}

// FUNCTION: 0x5298c0
void get_normal_on_centre_line_at_param(float param, int start_vertex, VECTOR *normal)
{
	VECTOR *p1;
	VECTOR *p2;
	VECTOR *p3;
	VECTOR *p4;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	p1 = &do_not_use_externd_ai_track->normals[indices[0]];
	p2 = &do_not_use_externd_ai_track->normals[indices[1]];
	p3 = &do_not_use_externd_ai_track->normals[indices[2]];
	p4 = &do_not_use_externd_ai_track->normals[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(normal, p1, p2, p3, p4, interpolant);
	vector_xyz_safe_normalise_function(normal, normal);
}

// FUNCTION: 0x529960
void get_tangent_on_centre_line_at_param(float param, int start_vertex, VECTOR *tangent)
{
	float x;
	float y;
	float z;

	get_normal_on_centre_line_at_param(param, start_vertex, tangent);
	x = tangent->x;
	y = tangent->y;
	z = tangent->z;
	tangent->z = -x;
	tangent->x = z;
	tangent->y = y;
	tangent->w = 0.0f;
}

// FUNCTION: 0x5299b0
void get_position_on_pitlane_from_param(float param, VECTOR *position)
{
	VECTOR *p1;
	VECTOR *p2;
	VECTOR *p3;
	VECTOR *p4;
	float interpolant;
	int indices[4];

	indices[1] = calc_current_pit_vertex(param, 0);
	indices[0] = MAX(indices[1] - 1, 0);
	indices[2] = MIN(indices[1] + 1, do_not_use_externd_ai_track->num_pitlane_vecs);
	indices[3] = MIN(indices[1] + 2, do_not_use_externd_ai_track->num_pitlane_vecs);
	p1 = &do_not_use_externd_ai_track->pitlane_positions[indices[0]];
	p2 = &do_not_use_externd_ai_track->pitlane_positions[indices[1]];
	p3 = &do_not_use_externd_ai_track->pitlane_positions[indices[2]];
	p4 = &do_not_use_externd_ai_track->pitlane_positions[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->pitlane_interpolants[indices[1]]) /
		(do_not_use_externd_ai_track->pitlane_interpolants[indices[2]] - do_not_use_externd_ai_track->pitlane_interpolants[indices[1]]);
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, p1, p2, p3, p4, interpolant);
}

// FUNCTION: 0x529a90
void get_tangent_on_pitlane_at_param(float param, VECTOR *tangent)
{
	VECTOR *p1;
	VECTOR *p2;
	VECTOR *p3;
	VECTOR *p4;
	VECTOR pos1;
	VECTOR pos2;
	float tangent_size;
	float interpolant;
	int indices[4];

	tangent_size = MAX(5.0f / do_not_use_externd_ai_track->pitlane_length, 0.001f);
	indices[1] = calc_current_pit_vertex(param, 0);
	indices[0] = MAX(indices[1] - 1, 0);
	indices[2] = MIN(indices[1] + 1, do_not_use_externd_ai_track->num_pitlane_vecs);
	indices[3] = MIN(indices[1] + 2, do_not_use_externd_ai_track->num_pitlane_vecs);
	p1 = &do_not_use_externd_ai_track->pitlane_positions[indices[0]];
	p2 = &do_not_use_externd_ai_track->pitlane_positions[indices[1]];
	p3 = &do_not_use_externd_ai_track->pitlane_positions[indices[2]];
	p4 = &do_not_use_externd_ai_track->pitlane_positions[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->pitlane_interpolants[indices[1]]) /
		(do_not_use_externd_ai_track->pitlane_interpolants[indices[2]] - do_not_use_externd_ai_track->pitlane_interpolants[indices[1]]);
	interpolant = normalise_interpolant(interpolant);
	if (interpolant < 1.0f - tangent_size)
	{
		get_3d_vector_from_catmull_rom_spline(&pos1, p1, p2, p3, p4, interpolant);
		get_3d_vector_from_catmull_rom_spline(&pos2, p1, p2, p3, p4, interpolant + tangent_size);
		VECTOR_SUBTRACT(*tangent, pos2, pos1);
	}
	else
	{
		get_3d_vector_from_catmull_rom_spline(&pos1, p1, p2, p3, p4, 1.0f - tangent_size);
		get_3d_vector_from_catmull_rom_spline(&pos2, p1, p2, p3, p4, 1.0f);
		VECTOR_SUBTRACT(*tangent, pos2, pos1);
	}
	vector_xyz_safe_normalise_function(tangent, tangent);
}

// FUNCTION: 0x529c50
void get_normal_on_pitlane_at_param(float param, VECTOR *normal)
{
	get_tangent_on_pitlane_at_param(param, normal);
	rotate_vector_in_xz_plane(normal, PI * 0.5);
}

// FUNCTION: 0x529c80
void get_position_on_garage_line_from_param(float param, VECTOR *position)
{
	VECTOR *p1;
	VECTOR *p2;
	VECTOR *p3;
	VECTOR *p4;
	float interpolant;
	int indices[4];

	indices[1] = calc_current_garage_line_vertex(param, 0);
	indices[0] = MAX(indices[1] - 1, 0);
	indices[2] = MIN(indices[1] + 1, do_not_use_externd_ai_track->num_garage_line_vecs);
	indices[3] = MIN(indices[1] + 2, do_not_use_externd_ai_track->num_garage_line_vecs);
	p1 = &do_not_use_externd_ai_track->garage_line_positions[indices[0]];
	p2 = &do_not_use_externd_ai_track->garage_line_positions[indices[1]];
	p3 = &do_not_use_externd_ai_track->garage_line_positions[indices[2]];
	p4 = &do_not_use_externd_ai_track->garage_line_positions[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->garage_line_interpolants[indices[1]]) /
		(do_not_use_externd_ai_track->garage_line_interpolants[indices[2]] - do_not_use_externd_ai_track->garage_line_interpolants[indices[1]]);
	interpolant = normalise_interpolant(interpolant);
	get_3d_vector_from_catmull_rom_spline(position, p1, p2, p3, p4, interpolant);
}

// FUNCTION: 0x529d60
float get_racing_line_offset_from_interpolant(float param, int start_vertex)
{
	float p1;
	float p2;
	float p3;
	float p4;
	float offset;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	p1 = do_not_use_externd_ai_track->racing_line_offsets[indices[0]];
	p2 = do_not_use_externd_ai_track->racing_line_offsets[indices[1]];
	p3 = do_not_use_externd_ai_track->racing_line_offsets[indices[2]];
	p4 = do_not_use_externd_ai_track->racing_line_offsets[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) / (do_not_use_externd_ai_track->interpolants[indices[2]] - do_not_use_externd_ai_track->interpolants[indices[1]]);
	interpolant = normalise_interpolant(interpolant);
	get_1d_float_from_catmull_rom_spline(&offset, p1, p2, p3, p4, interpolant);
	return offset;
}

// FUNCTION: 0x529e10
float get_offset_from_centre_line_from_interpolant_and_position(float interpolant, VECTOR *position)
{
	VECTOR difference;
	VECTOR normal;
	VECTOR spline_pos;
	float offset;
	int current_vertex = calc_current_vertex(interpolant, 0);

	get_position_on_centre_line_from_param(interpolant, current_vertex, &spline_pos);
	offset = vector_xz_range(&spline_pos, position);
	VECTOR_SUBTRACT(difference, *position, spline_pos);
	get_normal_on_centre_line_at_param(interpolant, current_vertex, &normal);
	offset *= SIGN(vector_xyz_dot_product_function(&difference, &normal));
	return offset;
}

// FUNCTION: 0x529ec0
float get_offset_from_racing_line(float interpolant, int current_vertex, VECTOR *position)
{
	VECTOR difference;
	VECTOR spline_pos;
	VECTOR normal;
	float offset;

	get_position_on_racing_line_from_param(interpolant, current_vertex, &spline_pos);
	offset = vector_xz_range(&spline_pos, position);
	VECTOR_SUBTRACT(difference, *position, spline_pos);
	get_normal_on_centre_line_at_param(interpolant, current_vertex, &normal);
	offset *= SIGN(vector_xyz_dot_product_function(&difference, &normal));
	return offset;
}

// FUNCTION: 0x529f70
float get_distance_along_track_from_interpolant(float interpolant)
{
	return interpolant * do_not_use_externd_ai_track->length;
}

// FUNCTION: 0x529f90
float get_interpolant_from_distance_along_track(float distance, int normalised)
{
	if (normalised)
	{
		while (distance > do_not_use_externd_ai_track->length)
			distance -= do_not_use_externd_ai_track->length;
		while (distance < 0.0f)
			distance += do_not_use_externd_ai_track->length;
	}
	return distance / do_not_use_externd_ai_track->length;
}

// FUNCTION: 0x529ff0
float get_radius_at_param(float param, int start_vertex)
{
	float r1;
	float r2;
	float r3;
	float r4;
	float radius;
	float interpolant;
	int indices[4];

	indices[1] = start_vertex;
	get_spline_indices_from_base_index(indices, do_not_use_externd_ai_track->num_vecs);
	r1 = do_not_use_externd_ai_track->radii[indices[0]];
	r2 = do_not_use_externd_ai_track->radii[indices[1]];
	r3 = do_not_use_externd_ai_track->radii[indices[2]];
	r4 = do_not_use_externd_ai_track->radii[indices[3]];
	interpolant = (param - do_not_use_externd_ai_track->interpolants[indices[1]]) * do_not_use_externd_ai_track->number_of_vertices;
	interpolant = normalise_interpolant(interpolant);
	get_1d_float_from_catmull_rom_spline(&radius, r1, r2, r3, r4, interpolant);
	return radius;
}

// FUNCTION: 0x52a090
void calculate_attitude_corrected_widths_and_camber(void)
{
	VECTOR normal;
	float camber_angle;
	int vertex_loop;
	float width;
	float height;
	float h1;
	float h2;
	VECTOR position_1;
	VECTOR position_2;
	float param;

	normal.x = 0.0f;
	normal.y = 1.0f;
	normal.z = 0.0f;
	normal.w = 0.0f;
	for (vertex_loop = 0; vertex_loop < do_not_use_externd_ai_track->num_vecs; vertex_loop++)
	{
		int start_vertex;

		width = do_not_use_externd_ai_track->widths[vertex_loop];
		param = do_not_use_externd_ai_track->vertex_spacing * do_not_use_externd_ai_track->one_over_length * (float)vertex_loop;
		param = CLAMP(param, 0.0f, 1.0f);
		start_vertex = MAX(vertex_loop - 1, 0);
		get_position_with_offset_on_centre_line(param, start_vertex, width * 0.5f, &position_1);
		get_3d_ground_elevation(position_1, 0, &h1, &normal, NULL);
		get_position_with_offset_on_centre_line(param, start_vertex, -width * 0.5f, &position_2);
		get_3d_ground_elevation(position_2, 0, &h2, &normal, NULL);
		height = (h2 - h1) / width;
		camber_angle = (float)asin(CLAMP(height, -1.0f, 1.0f));
		do_not_use_externd_ai_track->cambers[vertex_loop] = camber_angle;
	}
}

// FUNCTION: 0x52a220
float find_interpolant_on_track_for_point(VECTOR *point, int start_vertex, int end_vertex)
{
	VECTOR v1;
	VECTOR v2;
	VECTOR intercept_to_start;
	float ip1;
	float result;
	float distance1;
	float distance2;
	float sqr_range;
	float second_smallest_sqr_range;
	float smallest_sqr_range;
	int base_vertex;
	int second_vertex;
	int target_vertex;
	int current_vertex;
	int second_target_vertex;

	if (end_vertex < start_vertex)
		end_vertex += do_not_use_externd_ai_track->num_vecs;
	target_vertex = -1;
	second_target_vertex = -1;
	current_vertex = start_vertex;
	second_smallest_sqr_range = MAXIMUM_FLOAT;
	smallest_sqr_range = MAXIMUM_FLOAT;
	while (end_vertex >= 0)
	{
		sqr_range = vector_xyz_sqr_range(point, &do_not_use_externd_ai_track->positions[current_vertex]);
		if (sqr_range < smallest_sqr_range)
		{
			second_target_vertex = target_vertex;
			second_smallest_sqr_range = smallest_sqr_range;
			target_vertex = current_vertex;
			smallest_sqr_range = sqr_range;
		}
		else if (sqr_range < second_smallest_sqr_range)
		{
			second_target_vertex = current_vertex;
			second_smallest_sqr_range = sqr_range;
		}
		end_vertex--;
		current_vertex++;
	}
	if (target_vertex != -1)
	{
		VECTOR intercept;
		float ip2;

		ip1 = do_not_use_externd_ai_track->interpolants[target_vertex];
		ip2 = do_not_use_externd_ai_track->interpolants[second_target_vertex];
		distance2 = second_smallest_sqr_range;
		if ((float)fabs(ip1 - ip2) < 0.5f)
		{
			base_vertex = ip1 < ip2 ? target_vertex : second_target_vertex;
			second_vertex = ip1 < ip2 ? second_target_vertex : target_vertex;
		}
		else
		{
			base_vertex = ip1 < ip2 ? second_target_vertex : target_vertex;
			second_vertex = ip1 < ip2 ? target_vertex : second_target_vertex;
		}
		VECTOR_COPY(v1, do_not_use_externd_ai_track->positions[base_vertex]);
		VECTOR_COPY(v2, do_not_use_externd_ai_track->positions[second_vertex]);
		get_2d_distance_and_intercept_of_point_and_line(&v1, &v2, point, &intercept, &distance2);
		VECTOR_SUBTRACT(intercept_to_start, intercept, v1);
		distance1 = vector_xyz_magnitude(&intercept_to_start);
		distance1 = CLAMP(distance1, 0.0f, do_not_use_externd_ai_track->vertex_spacing);
		result = distance1 * do_not_use_externd_ai_track->one_over_length + do_not_use_externd_ai_track->interpolants[base_vertex];
	}
	else
		result = 0.0f;
	return result;
}

// FUNCTION: 0x52a440
float get_track_length_from_track_file(char *track_name)
{
	TAG_MEMORY_FILE *tag_file_ptr;
	float track_length;
	int eof = 0;
	char filename[MAX_FILENAME_LENGTH];

	safe_strcpy(filename, MAX_FILENAME_LENGTH, "TRACKS\\");
	safe_strcat(filename, MAX_FILENAME_LENGTH, track_name);
	tr_create_ai_track();
	tag_file_ptr = load_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), filename, TAG_FILE_ASCII, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	track_length = -1.0f;
	while (!eof)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_UNKNOWN_ALPHA:
			case FILE_TAG_UNKNOWN_NUMBER:
				get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_RACING_LINE_LENGTH:
				track_length = get_next_file_float(tag_file_ptr);
				break;
			case FILE_TAG_END:
				close_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), tag_file_ptr);
				eof = 1;
				break;
		}
	}
	return track_length;
}

// FUNCTION: 0x52a500
int get_track_reverse_flag_from_track_file(char *track_name)
{
	TAG_MEMORY_FILE *tag_file_ptr;
	int next_tag;
	int reverse_flag = 0;
	char filename[MAX_FILENAME_LENGTH];
	char buffer[MAX_FILENAME_LENGTH];

	safe_strcpy(filename, MAX_FILENAME_LENGTH, "TRACKS\\");
	safe_strcat(filename, MAX_FILENAME_LENGTH, track_name);
	tag_file_ptr = load_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), filename, TAG_FILE_ASCII, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	next_tag = check_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
	while (next_tag != FILE_TAG_TRACK_TOOL_DATA)
	{
		int tag = get_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);

		switch (tag)
		{
			case FILE_TAG_TRACK_TOOL_HEADER:
				break;
			case FILE_TAG_TRACK_TOOL_CREATION_DATE:
			case FILE_TAG_TRACK_TOOL_SCENE_NAME:
				get_next_file_string(tag_file_ptr, buffer, MAX_FILENAME_LENGTH);
				break;
			case FILE_TAG_TRACK_TOOL_TIMESTAMP:
				get_next_file_int(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_VERSION_NUMBER:
				get_next_file_int(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_REVERSE_FLAG:
				reverse_flag = get_next_file_int(tag_file_ptr);
				break;
			case FILE_TAG_TRACK_TOOL_TOLERANCE:
				get_next_file_float(tag_file_ptr);
				break;
			default:
#line 2174 "\fr3\source\ai_track\ai_track.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("AI_TRACK: load header encountered an unknown data file tag %d", tag);
				break;
		}
		next_tag = check_next_file_tag(tag_file_ptr, FILE_TAG_APPLICATION_DATABASE);
	}
	close_tag_memory_file(get_game_memory_pool(GAME_POOL_TRACK), tag_file_ptr);
	return reverse_flag;
}
