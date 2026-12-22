/* \modules5\graphics\pc\clip.c: clipping screen polygons to the viewport, one edge after another. TIR's clip.c has the same functions
   (its PC-only ones are gone there); the names of the edge functions and of the clipped_ list pointers are ours.
   Original range 0x40f510-0x40fe63. */

#include <ui_sys.h>
#include <clip.h>

#define NUM_CLIP_VERTICES 64

/* A float moved to where its lowest mantissa bits are the integer; 0x4b40005a is the float 12583002.0. */
#define FLOAT_TO_INT_BIAS 12583002.0
#define FLOAT_BITS_TO_INT(x) (*(int *)&(x) - 0x4b40005a)

typedef void (*INSERT_VERTEX_FUNCTION)(VERTEX *vertex1, VERTEX *vertex2);

/* The original keeps the write to j behind the one to i in the ymin and ymax functions; only a volatile write does that here. */
#define CLIP_VERTEX_J (*(volatile float *)&clip_vertices[clip_3d_coord].j)

extern UI_VIEWPORT ui_viewport;

extern void set_ui_viewport_with_offset(float x1, float y1, float x2, float y2, float x_offset, float y_offset);
extern int get_ui_viewport_outcode(float x, float y);
extern void func_425940(float hither, float yonder, float zbuffer_zmin, float zbuffer_zmax);

/* Indexed by the sign of a distance to the edge: -1 is outside. */
int left_clip_bit_array[2] = {OUTCODE_XMIN, 0};
int right_clip_bit_array[2] = {OUTCODE_XMAX, 0};
int top_clip_bit_array[2] = {OUTCODE_YMIN, 0};
int bottom_clip_bit_array[2] = {OUTCODE_YMAX, 0};

VERTEX clip_vertices[NUM_CLIP_VERTICES];
int clip_3d_coord;
float clip_hither;
float clip_hither_reciprocal;
float clip_yonder;
float clip_yonder_reciprocal;
int number_of_xmin_coordinates_inserted;
int number_of_xmax_coordinates_inserted;
int number_of_ymin_coordinates_inserted;
int number_of_ymax_coordinates_inserted;
int number_of_polygons_screen_clipped;
VERTEX *clipped_first_vertex;
VERTEX *clipped_last_vertex;
VERTEX *clipped_current_vertex;
VERTEX *clipped_next_vertex;

VERTEX *clip_3d_polygon_edge(VERTEX *polygon, INSERT_VERTEX_FUNCTION insert_vertex, int outcode);
void interpolate_clip_vertex(VERTEX *vertex1, VERTEX *vertex2, double t, VERTEX *vertex);
void insert_xmin_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_xmax_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_ymin_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_ymax_vertex(VERTEX *vertex1, VERTEX *vertex2);

// FUNCTION: 0x40f510
void initialise_3d_clip_system(void)
{
}

// FUNCTION: 0x40f520
void reset_clip_statistics(void)
{
	number_of_xmin_coordinates_inserted = 0;
	number_of_xmax_coordinates_inserted = 0;
	number_of_ymin_coordinates_inserted = 0;
	number_of_ymax_coordinates_inserted = 0;
	number_of_polygons_screen_clipped = 0;
}

// FUNCTION: 0x40f550
void report_clip_statistics(void)
{
}

// FUNCTION: 0x40f560
void set_3d_clip_extents(float yonder, float hither, float xmin, float ymin, float xmax, float ymax, float zbuffer_zmin, float zbuffer_zmax)
{
	clip_yonder = yonder;
	clip_hither = hither;
	clip_yonder_reciprocal = 1.0f / yonder;
	clip_hither_reciprocal = 1.0f / hither;
	set_ui_viewport_with_offset(xmin, ymin, xmax, ymax, zbuffer_zmin, zbuffer_zmax);
	func_425940(hither, yonder, zbuffer_zmin, zbuffer_zmax);
}

// FUNCTION: 0x40f5c0
VERTEX *clip_3d_polygon(VERTEX *polygon, int outcode)
{
	number_of_polygons_screen_clipped++;
	if (outcode & OUTCODE_XMIN)
	{
		polygon = clip_3d_polygon_edge(polygon, insert_xmin_vertex, OUTCODE_XMIN);
		if (!polygon)
			return 0;
	}
	if (outcode & OUTCODE_XMAX)
	{
		polygon = clip_3d_polygon_edge(polygon, insert_xmax_vertex, OUTCODE_XMAX);
		if (!polygon)
			return 0;
	}
	if (outcode & OUTCODE_YMIN)
	{
		polygon = clip_3d_polygon_edge(polygon, insert_ymin_vertex, OUTCODE_YMIN);
		if (!polygon)
			return 0;
	}
	if (outcode & OUTCODE_YMAX)
	{
		polygon = clip_3d_polygon_edge(polygon, insert_ymax_vertex, OUTCODE_YMAX);
		if (!polygon)
			return 0;
	}
	return polygon;
}

// FUNCTION: 0x40f640
VERTEX *clip_3d_polygon_edge(VERTEX *polygon, INSERT_VERTEX_FUNCTION insert_vertex, int outcode)
{
	clipped_current_vertex = polygon;
	clipped_last_vertex = 0;
	clipped_first_vertex = 0;
	clipped_next_vertex = polygon->next_vertex;
	if (!(polygon->outcode & outcode))
	{
		clipped_first_vertex = polygon;
		clipped_last_vertex = polygon;
		polygon->next_vertex = 0;
	}
	while (clipped_next_vertex)
	{
		if (!(clipped_next_vertex->outcode & outcode))
		{
			if (clipped_current_vertex->outcode & outcode)
				insert_vertex(clipped_current_vertex, clipped_next_vertex);
			clipped_last_vertex->next_vertex = clipped_next_vertex;
			clipped_last_vertex = clipped_next_vertex;
		}
		else
		{
			if (!(clipped_current_vertex->outcode & outcode))
				insert_vertex(clipped_current_vertex, clipped_next_vertex);
		}
		clipped_current_vertex = clipped_next_vertex;
		clipped_next_vertex = clipped_next_vertex->next_vertex;
	}
	if (!clipped_last_vertex)
		return 0;
	if ((clipped_current_vertex->outcode & outcode) ^ (polygon->outcode & outcode))
		insert_vertex(clipped_current_vertex, polygon);
	clipped_last_vertex->next_vertex = 0;
	return clipped_first_vertex;
}

// FUNCTION: 0x40f760
void interpolate_clip_vertex(VERTEX *vertex1, VERTEX *vertex2, double t, VERTEX *vertex)
{
	int alpha = vertex2->colour1.a;
	int green_delta;
	int alpha_delta = alpha - vertex1->colour1.a;
	float red_value;
	int red;
	float specular_value;
	float alpha_value;
	float blue_value;
	int specular_delta;
	int fog = vertex2->fog;
	int green;
	float green_value;
	int fog_delta = fog - vertex1->fog;
	int blue_delta;
	int blue;
	int red_delta;
	float fog_value;
	int specular = vertex2->specular;

	specular_delta = specular - vertex1->specular;
	red = vertex2->colour1.r;
	red_delta = red - vertex1->colour1.r;
	green = vertex2->colour1.g;
	green_delta = green - vertex1->colour1.g;
	blue = vertex2->colour1.b;
	blue_delta = blue - vertex1->colour1.b;
	alpha_value = alpha_delta * t + vertex2->colour1.a;
	fog_value = fog_delta * t + vertex2->fog;
	specular_value = specular_delta * t + vertex2->specular;
	red_value = red_delta * t + vertex2->colour1.r;
	green_value = green_delta * t + vertex2->colour1.g;
	blue_value = blue_delta * t + vertex2->colour1.b;
	red_value += FLOAT_TO_INT_BIAS;
	blue_value += FLOAT_TO_INT_BIAS;
	green_value += FLOAT_TO_INT_BIAS;
	fog_value += FLOAT_TO_INT_BIAS;
	alpha_value += FLOAT_TO_INT_BIAS;
	specular_value += FLOAT_TO_INT_BIAS;
	alpha = FLOAT_BITS_TO_INT(alpha_value);
	fog = FLOAT_BITS_TO_INT(fog_value);
	specular = FLOAT_BITS_TO_INT(specular_value);
	red = FLOAT_BITS_TO_INT(red_value);
	green = FLOAT_BITS_TO_INT(green_value);
	blue = FLOAT_BITS_TO_INT(blue_value);
	vertex->colour1.a = alpha;
	vertex->fog = fog;
	vertex->specular = specular;
	vertex->colour1.r = red;
	vertex->colour1.g = green;
	vertex->colour1.b = blue;
	clip_vertices[clip_3d_coord].u = (vertex2->u - vertex1->u) * t + vertex2->u;
	clip_vertices[clip_3d_coord].v = (vertex2->v - vertex1->v) * t + vertex2->v;
}

// FUNCTION: 0x40f990
void insert_xmin_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	VERTEX *vertex;
	double t;
	double distance;

	if (vertex1->j > vertex2->j)
	{
		vertex = vertex1;
		vertex1 = vertex2;
		vertex2 = vertex;
	}
	distance = ui_viewport.x1 - vertex2->i;
	t = distance / (vertex2->i - vertex1->i);
	interpolate_clip_vertex(vertex1, vertex2, t, &clip_vertices[clip_3d_coord]);
	clip_vertices[clip_3d_coord].i = ui_viewport.x1;
	clip_vertices[clip_3d_coord].j = (vertex2->j - vertex1->j) * t + vertex2->j;
	clip_vertices[clip_3d_coord].q = (vertex2->q - vertex1->q) * t + vertex2->q;
	clip_vertices[clip_3d_coord].z = 1.0f / clip_vertices[clip_3d_coord].q;
	clip_vertices[clip_3d_coord].outcode = get_ui_viewport_outcode(clip_vertices[clip_3d_coord].i, clip_vertices[clip_3d_coord].j);
	vertex = &clip_vertices[clip_3d_coord];
	if (!clipped_last_vertex)
	{
		clipped_first_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	else
	{
		clipped_last_vertex->next_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	clip_3d_coord++;
}

// FUNCTION: 0x40fa90
void insert_xmax_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	VERTEX *vertex;
	double t;
	double distance;

	if (vertex1->j > vertex2->j)
	{
		vertex = vertex1;
		vertex1 = vertex2;
		vertex2 = vertex;
	}
	distance = ui_viewport.x2 - vertex2->i;
	t = distance / (vertex2->i - vertex1->i);
	interpolate_clip_vertex(vertex1, vertex2, t, &clip_vertices[clip_3d_coord]);
	clip_vertices[clip_3d_coord].i = ui_viewport.x2;
	clip_vertices[clip_3d_coord].j = (vertex2->j - vertex1->j) * t + vertex2->j;
	clip_vertices[clip_3d_coord].q = (vertex2->q - vertex1->q) * t + vertex2->q;
	clip_vertices[clip_3d_coord].z = 1.0f / clip_vertices[clip_3d_coord].q;
	clip_vertices[clip_3d_coord].outcode = get_ui_viewport_outcode(clip_vertices[clip_3d_coord].i, clip_vertices[clip_3d_coord].j);
	vertex = &clip_vertices[clip_3d_coord];
	if (!clipped_last_vertex)
	{
		clipped_first_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	else
	{
		clipped_last_vertex->next_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	clip_3d_coord++;
}

// FUNCTION: 0x40fb90
void insert_ymin_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	VERTEX *vertex;
	double t;
	double distance;

	if (vertex1->i > vertex2->i)
	{
		vertex = vertex1;
		vertex1 = vertex2;
		vertex2 = vertex;
	}
	distance = ui_viewport.y1 - vertex2->j;
	t = distance / (vertex2->j - vertex1->j);
	interpolate_clip_vertex(vertex1, vertex2, t, &clip_vertices[clip_3d_coord]);
	clip_vertices[clip_3d_coord].i = (vertex2->i - vertex1->i) * t + vertex2->i;
	CLIP_VERTEX_J = ui_viewport.y1;
	clip_vertices[clip_3d_coord].q = (vertex2->q - vertex1->q) * t + vertex2->q;
	clip_vertices[clip_3d_coord].z = 1.0f / clip_vertices[clip_3d_coord].q;
	clip_vertices[clip_3d_coord].outcode = get_ui_viewport_outcode(clip_vertices[clip_3d_coord].i, clip_vertices[clip_3d_coord].j);
	vertex = &clip_vertices[clip_3d_coord];
	if (!clipped_last_vertex)
	{
		clipped_first_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	else
	{
		clipped_last_vertex->next_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	clip_3d_coord++;
}

// FUNCTION: 0x40fc90
void insert_ymax_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	VERTEX *vertex;
	double t;
	double distance;

	if (vertex1->i > vertex2->i)
	{
		vertex = vertex1;
		vertex1 = vertex2;
		vertex2 = vertex;
	}
	distance = ui_viewport.y2 - vertex2->j;
	t = distance / (vertex2->j - vertex1->j);
	interpolate_clip_vertex(vertex1, vertex2, t, &clip_vertices[clip_3d_coord]);
	clip_vertices[clip_3d_coord].i = (vertex2->i - vertex1->i) * t + vertex2->i;
	CLIP_VERTEX_J = ui_viewport.y2;
	clip_vertices[clip_3d_coord].q = (vertex2->q - vertex1->q) * t + vertex2->q;
	clip_vertices[clip_3d_coord].z = 1.0f / clip_vertices[clip_3d_coord].q;
	clip_vertices[clip_3d_coord].outcode = get_ui_viewport_outcode(clip_vertices[clip_3d_coord].i, clip_vertices[clip_3d_coord].j);
	vertex = &clip_vertices[clip_3d_coord];
	if (!clipped_last_vertex)
	{
		clipped_first_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	else
	{
		clipped_last_vertex->next_vertex = vertex;
		clipped_last_vertex = vertex;
	}
	clip_3d_coord++;
}

// FUNCTION: 0x40fd90
int generate_3d_outcode(float i, float j)
{
	float xmax = ui_viewport.x2 - i;
	float xmin = i - ui_viewport.x1;
	float ymax = ui_viewport.y2 - j;
	float ymin = j - ui_viewport.y1;
	int ixmax = *(int *)&xmax >> 31;
	int ixmin = *(int *)&xmin >> 31;
	int iymax = *(int *)&ymax >> 31;
	int iymin = *(int *)&ymin >> 31;
	int outcode = right_clip_bit_array[1 + ixmax];

	outcode |= left_clip_bit_array[1 + ixmin];
	outcode |= bottom_clip_bit_array[1 + iymax];
	outcode |= top_clip_bit_array[1 + iymin];
	return outcode;
}

// FUNCTION: 0x40fe20
int generate_3d_j_outcode(float j)
{
	float ymax = ui_viewport.y2 - j;
	float ymin = j - ui_viewport.y1;
	int iymax = *(int *)&ymax >> 31;
	int iymin = *(int *)&ymin >> 31;
	int outcode = bottom_clip_bit_array[1 + iymax];

	outcode |= top_clip_bit_array[1 + iymin];
	return outcode;
}
