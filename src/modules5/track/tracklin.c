/* \modules5\track\tracklin.c (FR2's file; the exe has no path): the racing line that is drawn on the track. Names are FR2's
   where it has them. Original range 0x467f10-0x468f24. */

#include <stddef.h>
#include <math.h>
#include <safemem.h>
#include <vector.h>
#include <rgb.h>
#include <d3dwrap.h>
#include <tracklin.h>

#define NUMBER_OF_MICRO_DIVISIONS 20
#define MAXIMUM_NUMBER_OF_POINT_PAIRS 10
#define RACING_LINE_HALF_WIDTH 0.3f
#define RACING_LINE_VERTEX_FORMAT 0x142			/* D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1 */
#define D3DFMT_INDEX16 101
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

/* the left and the right edge of the line at one place of the track */
typedef struct
{
	float left_x;
	float left_y;
	float left_z;
	float right_x;
	float right_y;
	float right_z;
	float interpolant;
} RACING_LINE_POINT_PAIR;

typedef struct
{
	int number_of_point_pairs;
	RACING_LINE_POINT_PAIR *point_pairs;
	float x;
	float y;
	float z;
} RACING_LINE_SEGMENT;

typedef struct
{
	float x;
	float y;
	float z;
	RGB_COLOUR colour;
	float u;
	float v;
} RACING_LINE_VERTEX;

typedef struct D3D_BUFFER D3D_BUFFER;
typedef struct TEXTURE_STRUCT TEXTURE;

extern VIEWPOINT *visual_3d_vp;
extern int depth_compare_function;

extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void get_3d_ground_elevation(VECTOR position, int unused1, float *height, VECTOR *normal, void *terrain_cache);

void get_racing_line_track_position(float interpolant, float offset, VECTOR *position);
RGB_COLOUR get_racing_line_colour(RACING_LINE_POINT_PAIR *point_pair, float interpolant);
float get_racing_line_fade(RACING_LINE_POINT_PAIR *point_pair, float interpolant);
void create_racing_line_render_buffers(void);
void destroy_racing_line_render_buffers(void);

int racing_line_initialised = 0;
MEMORY_POOL racing_line_memory_pool = NO_MEMORY_POOL;
RACING_LINE_POINT_PAIR *racing_line_point_pairs = NULL;
RACING_LINE_SEGMENT *racing_line_segments = NULL;
int racing_line_number_of_segments = 0;
float racing_line_segment_length = 0.0f;
TEXTURE *track_3d_racing_line_texture = NULL;
CALC_VERTEX_FUNCTION track_racing_line_calc_current_vertex = NULL;
POSITION_FUNCTION track_racing_line_get_unconstrained_position_with_offset = NULL;
FIND_INTERPOLANT_FUNCTION track_racing_line_find_interpolant_for_point = NULL;
D3D_BUFFER *racing_line_vertex_buffer = NULL;
D3D_BUFFER *racing_line_index_buffer = NULL;

RGB_COLOUR racing_line_colour;
float track_racing_line_spline_total_length;
int track_racing_line_number_of_vertices;

// FUNCTION: 0x467f10
void initialise_track_racing_line_system(CALC_VERTEX_FUNCTION calc_vertex_function, POSITION_FUNCTION position_function,
	FIND_INTERPOLANT_FUNCTION find_interpolant_function)
{
	racing_line_memory_pool = create_memory_pool("Track Racing Line");
	track_racing_line_calc_current_vertex = calc_vertex_function;
	track_racing_line_get_unconstrained_position_with_offset = position_function;
	track_racing_line_find_interpolant_for_point = find_interpolant_function;
}

// FUNCTION: 0x467f40
void set_track_racing_line_colour(RGB_COLOUR colour)
{
	racing_line_colour.r = colour.r;
	racing_line_colour.g = colour.g;
	racing_line_colour.b = colour.b;
	racing_line_colour.a = 255;
}

// FUNCTION: 0x467f70
void set_track_racing_line_texture(TEXTURE *texture)
{
	track_3d_racing_line_texture = texture;
}

// FUNCTION: 0x467f80
TEXTURE *get_track_racing_line_texture(void)
{
	return track_3d_racing_line_texture;
}

// FUNCTION: 0x467f90
void initialise_track_racing_line(float spline_total_length, int number_of_vertices)
{
	int micro_division;
	int next_segment_index;
	float interpolant;
	int sub_division_index;
	int finished;
	int total_number_of_point_pairs;
	int count;
	float cos_angle;

	track_racing_line_spline_total_length = spline_total_length;
	track_racing_line_number_of_vertices = number_of_vertices;
	racing_line_number_of_segments = spline_total_length * 0.1f;
	racing_line_segment_length = spline_total_length / racing_line_number_of_segments;
	racing_line_segments = safe_malloc_aligned_memory(racing_line_memory_pool, racing_line_number_of_segments * sizeof(RACING_LINE_SEGMENT), 0);
	for (count = 0; count < racing_line_number_of_segments; count++)
	{
		VECTOR normal;
		VECTOR position;

		interpolant = (float)count / racing_line_number_of_segments;
		get_racing_line_track_position(interpolant, 0.0f, &position);
		racing_line_segments[count].x = position.x;
		racing_line_segments[count].z = position.z;
		get_3d_ground_elevation(position, 0, &racing_line_segments[count].y, &normal, NULL);
	}
	total_number_of_point_pairs = 0;
	for (count = 0; count < racing_line_number_of_segments; count++)
	{
		VECTOR end_position;
		VECTOR start_position;
		int last_segment_index;
		VECTOR enter_vector;
		VECTOR exit_vector;
		float interpolant_increment;

		last_segment_index = count - 1;
		if (last_segment_index < 0)
			last_segment_index += racing_line_number_of_segments;
		next_segment_index = count + 1;
		if (next_segment_index >= racing_line_number_of_segments)
			next_segment_index -= racing_line_number_of_segments;
		enter_vector.x = racing_line_segments[count].x - racing_line_segments[last_segment_index].x;
		enter_vector.y = racing_line_segments[count].y - racing_line_segments[last_segment_index].y;
		enter_vector.z = racing_line_segments[count].z - racing_line_segments[last_segment_index].z;
		enter_vector.w = 0.0f;
		vector_xyz_safe_normalise_function(&enter_vector, &enter_vector);
		exit_vector.x = racing_line_segments[next_segment_index].x - racing_line_segments[count].x;
		exit_vector.y = racing_line_segments[next_segment_index].y - racing_line_segments[count].y;
		exit_vector.z = racing_line_segments[next_segment_index].z - racing_line_segments[count].z;
		exit_vector.w = 0.0f;
		vector_xyz_safe_normalise_function(&exit_vector, &exit_vector);
		cos_angle = vector_xyz_dot_product_function(&enter_vector, &exit_vector);
		if (cos_angle < 0.76604f)					/* 40 degrees */
			racing_line_segments[count].number_of_point_pairs = 10;
		else if (cos_angle < 0.86602f)				/* 30 */
			racing_line_segments[count].number_of_point_pairs = 9;
		else if (cos_angle < 0.93969f)				/* 20 */
			racing_line_segments[count].number_of_point_pairs = 8;
		else if (cos_angle < 0.96592f)				/* 15 */
			racing_line_segments[count].number_of_point_pairs = 7;
		else if (cos_angle < 0.9848f)				/* 10 */
			racing_line_segments[count].number_of_point_pairs = 6;
		else if (cos_angle < 0.99619f)				/* 5 */
			racing_line_segments[count].number_of_point_pairs = 5;
		else if (cos_angle < 0.99756f)				/* 4 */
			racing_line_segments[count].number_of_point_pairs = 4;
		else if (cos_angle < 0.99862f)				/* 3 */
			racing_line_segments[count].number_of_point_pairs = 3;
		else if (cos_angle < 0.99939f)				/* 2 */
			racing_line_segments[count].number_of_point_pairs = 2;
		else
			racing_line_segments[count].number_of_point_pairs = 1;
		do
		{
			finished = 1;
			interpolant = (float)count / racing_line_number_of_segments;
			interpolant_increment = 1.0f / racing_line_number_of_segments;
			interpolant_increment /= racing_line_segments[count].number_of_point_pairs;
			for (sub_division_index = 0; sub_division_index < racing_line_segments[count].number_of_point_pairs; sub_division_index++)
			{
				VECTOR position;
				float end_y;
				VECTOR normal;
				float start_y;
				float height;
				float t;
				float end_interpolant;

				interpolant = CLAMP(interpolant, 0.0f, 1.0f);
				get_racing_line_track_position(interpolant, 0.0f, &start_position);
				end_interpolant = CLAMP(interpolant + interpolant_increment, 0.0f, 1.0f);
				get_racing_line_track_position(end_interpolant, 0.0f, &end_position);
				start_position.y += 5.0f;
				end_position.y += 5.0f;
				get_3d_ground_elevation(start_position, 0, &start_y, &normal, NULL);
				get_3d_ground_elevation(end_position, 0, &end_y, &normal, NULL);
				start_position.y = start_y + 0.02f;
				end_position.y = end_y + 0.02f;
				interpolant += interpolant_increment;
				for (micro_division = 0; micro_division < NUMBER_OF_MICRO_DIVISIONS; micro_division++)
				{
					t = micro_division * 0.05f;
					position.x = end_position.x - start_position.x;
					position.y = end_position.y - start_position.y;
					position.z = end_position.z - start_position.z;
					position.w = end_position.w - start_position.w;
					position.x *= t;
					position.y *= t;
					position.z *= t;
					position.w *= t;
					position.x += start_position.x;
					position.y += start_position.y;
					position.z += start_position.z;
					position.w += start_position.w;
					position.y += 5.0f;
					get_3d_ground_elevation(position, 0, &height, &normal, NULL);
					if (height > position.y)
					{
						finished = 0;
						break;
					}
				}
				if (!finished)
					break;
			}
			if (!finished)
			{
				if (racing_line_segments[count].number_of_point_pairs >= MAXIMUM_NUMBER_OF_POINT_PAIRS)
					finished = 1;
				else
					racing_line_segments[count].number_of_point_pairs++;
			}
		} while (!finished);
		total_number_of_point_pairs += racing_line_segments[count].number_of_point_pairs;
	}
	racing_line_point_pairs = safe_malloc_aligned_memory(racing_line_memory_pool, total_number_of_point_pairs * sizeof(RACING_LINE_POINT_PAIR), 0);
	total_number_of_point_pairs = 0;
	for (count = 0; count < racing_line_number_of_segments; count++)
	{
		float interpolant_increment;
		VECTOR normal;
		VECTOR left_point;
		VECTOR right_point;
		float left_y;
		float right_y;
		float this_interpolant;

		interpolant = (float)count / racing_line_number_of_segments;
		interpolant_increment = 1.0f / racing_line_number_of_segments;
		racing_line_segments[count].point_pairs = &racing_line_point_pairs[total_number_of_point_pairs];
		interpolant_increment /= racing_line_segments[count].number_of_point_pairs;
		for (sub_division_index = 0; sub_division_index < racing_line_segments[count].number_of_point_pairs; sub_division_index++)
		{
			this_interpolant = CLAMP(interpolant, 0.0f, 1.0f);
			get_racing_line_track_position(this_interpolant, RACING_LINE_HALF_WIDTH, &left_point);
			get_racing_line_track_position(this_interpolant, -RACING_LINE_HALF_WIDTH, &right_point);
			get_3d_ground_elevation(left_point, 0, &left_y, &normal, NULL);
			get_3d_ground_elevation(right_point, 0, &right_y, &normal, NULL);
			racing_line_point_pairs[total_number_of_point_pairs].left_x = left_point.x;
			racing_line_point_pairs[total_number_of_point_pairs].left_y = left_y + 0.08f;
			racing_line_point_pairs[total_number_of_point_pairs].left_z = left_point.z;
			racing_line_point_pairs[total_number_of_point_pairs].right_x = right_point.x;
			racing_line_point_pairs[total_number_of_point_pairs].right_y = right_y + 0.08f;
			racing_line_point_pairs[total_number_of_point_pairs].right_z = right_point.z;
			racing_line_point_pairs[total_number_of_point_pairs].interpolant = this_interpolant;
			interpolant = this_interpolant + interpolant_increment;
			total_number_of_point_pairs++;
		}
	}
	create_racing_line_render_buffers();
	racing_line_colour.r = 207;
	racing_line_colour.g = 30;
	racing_line_colour.b = 69;
	racing_line_colour.a = 255;
	racing_line_initialised = 1;
}

// FUNCTION: 0x4687c0
void deinitialise_track_racing_line(void)
{
	destroy_racing_line_render_buffers();
	if (racing_line_point_pairs)
	{
		safe_free(racing_line_memory_pool, racing_line_point_pairs);
		racing_line_point_pairs = NULL;
	}
	if (racing_line_segments)
	{
		safe_free(racing_line_memory_pool, racing_line_segments);
		racing_line_segments = NULL;
	}
	racing_line_number_of_segments = 0;
	racing_line_segment_length = 0.0f;
	racing_line_initialised = 0;
}

// FUNCTION: 0x468830
void get_racing_line_track_position(float interpolant, float offset, VECTOR *position)
{
	int vertex = track_racing_line_calc_current_vertex(interpolant, 0);

	track_racing_line_get_unconstrained_position_with_offset(interpolant, vertex, offset, position);
}

// FUNCTION: 0x468860
RGB_COLOUR get_racing_line_colour(RACING_LINE_POINT_PAIR *point_pair, float interpolant)
{
	float fade = get_racing_line_fade(point_pair, interpolant);
	RGB_COLOUR colour;

	colour.r = racing_line_colour.r * fade;
	colour.g = racing_line_colour.g * fade;
	colour.b = racing_line_colour.b * fade;
	colour.a = 255;
	return colour;
}

// FUNCTION: 0x4688d0
float get_racing_line_fade(RACING_LINE_POINT_PAIR *point_pair, float interpolant)
{
	float fade;
	float distance;
	float interpolant_difference;

	interpolant_difference = point_pair->interpolant - interpolant;
	if ((float)fabs(interpolant_difference) > 0.5f)
	{
		if (interpolant < point_pair->interpolant)
			interpolant_difference = point_pair->interpolant - (1.0f + interpolant);
		else
			interpolant_difference = 1.0f + point_pair->interpolant - interpolant;
	}
	distance = interpolant_difference * track_racing_line_spline_total_length;
	fade = 1.0f;
	if (distance < -100.0f)
	{
		distance = -distance;
		distance -= 100.0f;
		distance = CLAMP(distance, 0.0f, 40.0f);
		fade -= distance / 40.0f;
	}
	else if (distance > 100.0f)
	{
		distance -= 100.0f;
		distance = CLAMP(distance, 0.0f, 40.0f);
		fade -= distance / 40.0f;
	}
	return fade;
}

// FUNCTION: 0x468a30
void create_racing_line_render_buffers(void)
{
	int loop;
	int vertex;
	unsigned short *index;
	int size;

	racing_line_vertex_buffer = create_d3d_vertex_buffer(racing_line_number_of_segments * 2 * sizeof(RACING_LINE_VERTEX), 8, RACING_LINE_VERTEX_FORMAT, 1);
	size = racing_line_number_of_segments * 6 * sizeof(unsigned short);
	racing_line_index_buffer = create_d3d_index_buffer(size, 8, D3DFMT_INDEX16, 1);
	index = lock_d3d_index_buffer(racing_line_index_buffer, 0, size, 0);
	vertex = 0;
	for (loop = 0; loop < racing_line_number_of_segments; loop++)
	{
		*index++ = vertex;
		*index++ = vertex + 2;
		*index++ = vertex + 1;
		*index++ = vertex + 2;
		*index++ = vertex + 3;
		*index++ = vertex + 1;
		vertex += 2;
	}
	unlock_d3d_index_buffer(racing_line_index_buffer);
}

// FUNCTION: 0x468b10
void destroy_racing_line_render_buffers(void)
{
	if (racing_line_vertex_buffer)
	{
		release_d3d_vertex_buffer(racing_line_vertex_buffer);
		racing_line_vertex_buffer = NULL;
	}
	if (racing_line_index_buffer)
	{
		release_d3d_index_buffer(racing_line_index_buffer);
		racing_line_index_buffer = NULL;
	}
}

// FUNCTION: 0x468b60
void draw_track_racing_line(VECTOR *position)
{
	VIEWPOINT world_vp;
	float interpolant;
	int count;
	int segment_index;
	int number_of_behind_segments;
	int number_of_infront_segments;
	int number_of_scanned_segments;
	int number_of_vertices;
	RACING_LINE_VERTEX *vertex;

	world_vp.xv.x = 1.0f;
	world_vp.xv.y = 0.0f;
	world_vp.xv.z = 0.0f;
	world_vp.xv.w = 0.0f;
	world_vp.yv.x = 0.0f;
	world_vp.yv.y = 1.0f;
	world_vp.yv.z = 0.0f;
	world_vp.yv.w = 0.0f;
	world_vp.zv.x = 0.0f;
	world_vp.zv.y = 0.0f;
	world_vp.zv.z = 1.0f;
	world_vp.zv.w = 0.0f;
	world_vp.position.x = -visual_3d_vp->position.x;
	world_vp.position.y = -visual_3d_vp->position.y;
	world_vp.position.z = -visual_3d_vp->position.z;
	world_vp.position.w = 1.0f;
	interpolant = track_racing_line_find_interpolant_for_point(position, 0, track_racing_line_number_of_vertices - 1);
	number_of_vertices = 0;
	number_of_behind_segments = (int)(140.0f / racing_line_segment_length) + 1;
	number_of_infront_segments = number_of_behind_segments;
	number_of_scanned_segments = number_of_behind_segments + number_of_infront_segments;
	segment_index = racing_line_number_of_segments * interpolant;
	segment_index -= number_of_behind_segments;

	
	vertex = lock_d3d_vertex_buffer(racing_line_vertex_buffer, 0, 0, 0);

	for (count = 0; count <= number_of_scanned_segments && number_of_vertices < racing_line_number_of_segments * 2; count++)
	{
		int this_segment_index;
		int number_of_point_pairs;
		RACING_LINE_POINT_PAIR *point_pairs;
		int point_pair_index;
		float texture_v;
		float texture_v_increment;

		this_segment_index = segment_index;
		if (this_segment_index < 0)
			this_segment_index += racing_line_number_of_segments;
		if (this_segment_index >= racing_line_number_of_segments)
			this_segment_index -= racing_line_number_of_segments;
		point_pairs = racing_line_segments[this_segment_index].point_pairs;
		number_of_point_pairs = racing_line_segments[this_segment_index].number_of_point_pairs;
		if (count)
		{
			RGB_COLOUR colour = get_racing_line_colour(point_pairs, interpolant);

			vertex->x = point_pairs->left_x;
			vertex->y = point_pairs->left_y;
			vertex->z = point_pairs->left_z;
			vertex->colour = colour;
			vertex->u = 0.0f;
			vertex->v = 4.0f;
			vertex++;
			vertex->x = point_pairs->right_x;
			vertex->y = point_pairs->right_y;
			vertex->z = point_pairs->right_z;
			vertex->colour = colour;
			vertex->u = 1.0f;
			vertex->v = 4.0f;
			vertex++;
			number_of_vertices += 2;
		}
		texture_v = 0.0f;
		texture_v_increment = 4.0f / number_of_point_pairs;
		for (point_pair_index = 0; point_pair_index < number_of_point_pairs && number_of_vertices < racing_line_number_of_segments * 2; point_pair_index++)
		{
			RGB_COLOUR colour = get_racing_line_colour(point_pairs, interpolant);

			vertex->x = point_pairs[point_pair_index].left_x;
			vertex->y = point_pairs[point_pair_index].left_y;
			vertex->z = point_pairs[point_pair_index].left_z;
			vertex->colour = colour;
			vertex->u = 0.0f;
			vertex->v = texture_v;
			vertex++;
			vertex->x = point_pairs[point_pair_index].right_x;
			vertex->y = point_pairs[point_pair_index].right_y;
			vertex->z = point_pairs[point_pair_index].right_z;
			vertex->colour = colour;
			vertex->u = 1.0f;
			vertex->v = texture_v;
			vertex++;
			number_of_vertices += 2;
			texture_v += texture_v_increment;
		}
		segment_index++;
	}
	unlock_d3d_vertex_buffer(racing_line_vertex_buffer);
	set_d3d_indices(racing_line_index_buffer, 0);
	set_d3d_stream(0, racing_line_vertex_buffer, sizeof(RACING_LINE_VERTEX));
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(RACING_LINE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_d3d_world_matrix(&world_vp);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_texture_without_flush(0, track_3d_racing_line_texture);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0x13, 2);
	set_d3d_render_state_without_flush(0x14, 2);
	set_d3d_render_state_without_flush(7, 1);
	set_d3d_render_state_without_flush(0x17, depth_compare_function);
	set_d3d_render_state_without_flush(0xe, 0);
	draw_d3d_triangle_list(0, number_of_vertices, 0, (number_of_vertices - 2) * 3);
	set_d3d_render_state_without_flush(0x1b, 0);
	set_d3d_render_state_without_flush(0x13, 5);
	set_d3d_render_state_without_flush(0x14, 6);
}
