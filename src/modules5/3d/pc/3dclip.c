/* 3d polygons clipped to the near and far clip planes and to the ground, before they are drawn. Nothing in the game calls these any more.
   The file's name and the names in it are ours. Original range 0x4493b0-0x44ad50. */

#include <stddef.h>
#include <fpu.h>
#include <3denvset.h>
#include <clip.h>

#define OUTCODE_YONDER 0x10
#define OUTCODE_HITHER 0x20
#define ALL_OUTCODES 0x3f

/* A float moved to where its lowest mantissa bits are the integer; 0x4b40005a is the float 12583002.0. */
#define FLOAT_TO_INT_BIAS 12583002.0
#define FLOAT_BITS_TO_INT(x) (*(int *)&(x) - 0x4b40005a)

extern VERTEX clip_vertices[];

VERTEX *plane_clipped_first_vertex;
VERTEX *plane_clipped_last_vertex;
VERTEX *plane_clipped_current_vertex;
VERTEX *plane_clipped_next_vertex;
int number_of_polygons_hither_clipped;
int number_of_polygons_yonder_clipped;

void insert_hither_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_yonder_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_hither_specular_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_yonder_specular_vertex(VERTEX *vertex1, VERTEX *vertex2);
void insert_ground_vertex(VERTEX *vertex1, VERTEX *vertex2);

// FUNCTION: 0x4493b0
VERTEX *hither_clip_3d_polygon(VERTEX *polygon, int *outcode)
{
	int or_outcode;
	int and_outcode;

	number_of_polygons_hither_clipped++;
	plane_clipped_first_vertex = NULL;
	plane_clipped_last_vertex = NULL;
	plane_clipped_current_vertex = polygon;
	plane_clipped_next_vertex = polygon->next_vertex;
	or_outcode = 0;
	and_outcode = ALL_OUTCODES;
	if (polygon->z >= clip_hither)
	{
		plane_clipped_first_vertex = polygon;
		plane_clipped_last_vertex = polygon;
		polygon->next_vertex = NULL;
		or_outcode |= polygon->outcode;
		and_outcode &= polygon->outcode;
	}
	while (plane_clipped_next_vertex)
	{
		if (!(plane_clipped_next_vertex->outcode & OUTCODE_HITHER))
		{
			or_outcode |= plane_clipped_next_vertex->outcode;
			and_outcode &= plane_clipped_next_vertex->outcode;
			if (plane_clipped_current_vertex->outcode & OUTCODE_HITHER)
			{
				insert_hither_vertex(plane_clipped_current_vertex, plane_clipped_next_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
			plane_clipped_last_vertex->next_vertex = plane_clipped_next_vertex;
			plane_clipped_last_vertex = plane_clipped_next_vertex;
		}
		else
		{
			if (!(plane_clipped_current_vertex->outcode & OUTCODE_HITHER))
			{
				insert_hither_vertex(plane_clipped_next_vertex, plane_clipped_current_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
		}
		plane_clipped_current_vertex = plane_clipped_next_vertex;
		plane_clipped_next_vertex = plane_clipped_next_vertex->next_vertex;
	}
	if ((plane_clipped_current_vertex->outcode & OUTCODE_HITHER) ^ (polygon->outcode & OUTCODE_HITHER))
	{
		if (plane_clipped_current_vertex->outcode & OUTCODE_HITHER)
			insert_hither_vertex(plane_clipped_current_vertex, polygon);
		else
			insert_hither_vertex(polygon, plane_clipped_current_vertex);
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (plane_clipped_last_vertex)
	{
		plane_clipped_last_vertex->next_vertex = NULL;
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (and_outcode || !plane_clipped_first_vertex)
		return NULL;
	*outcode = or_outcode;
	return plane_clipped_first_vertex;
}

// FUNCTION: 0x449580
VERTEX *yonder_clip_3d_polygon(VERTEX *polygon, int *outcode)
{
	int or_outcode;
	int and_outcode;

	number_of_polygons_yonder_clipped++;
	plane_clipped_first_vertex = NULL;
	plane_clipped_last_vertex = NULL;
	plane_clipped_current_vertex = polygon;
	plane_clipped_next_vertex = polygon->next_vertex;
	or_outcode = 0;
	and_outcode = ALL_OUTCODES;
	if (polygon->z <= clip_yonder)
	{
		plane_clipped_first_vertex = polygon;
		plane_clipped_last_vertex = polygon;
		polygon->next_vertex = NULL;
		or_outcode |= polygon->outcode;
		and_outcode &= polygon->outcode;
	}
	while (plane_clipped_next_vertex)
	{
		if (!(plane_clipped_next_vertex->outcode & OUTCODE_YONDER))
		{
			or_outcode |= plane_clipped_next_vertex->outcode;
			and_outcode &= plane_clipped_next_vertex->outcode;
			if (plane_clipped_current_vertex->outcode & OUTCODE_YONDER)
			{
				insert_yonder_vertex(plane_clipped_current_vertex, plane_clipped_next_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
			plane_clipped_last_vertex->next_vertex = plane_clipped_next_vertex;
			plane_clipped_last_vertex = plane_clipped_next_vertex;
		}
		else
		{
			if (!(plane_clipped_current_vertex->outcode & OUTCODE_YONDER))
			{
				insert_yonder_vertex(plane_clipped_next_vertex, plane_clipped_current_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
		}
		plane_clipped_current_vertex = plane_clipped_next_vertex;
		plane_clipped_next_vertex = plane_clipped_next_vertex->next_vertex;
	}
	if ((plane_clipped_current_vertex->outcode & OUTCODE_YONDER) ^ (polygon->outcode & OUTCODE_YONDER))
	{
		if (plane_clipped_current_vertex->outcode & OUTCODE_YONDER)
			insert_yonder_vertex(plane_clipped_current_vertex, polygon);
		else
			insert_yonder_vertex(polygon, plane_clipped_current_vertex);
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (plane_clipped_last_vertex)
	{
		plane_clipped_last_vertex->next_vertex = NULL;
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (and_outcode || !plane_clipped_first_vertex)
		return NULL;
	*outcode = or_outcode;
	return plane_clipped_first_vertex;
}

// FUNCTION: 0x449750
VERTEX *hither_clip_3d_specular_polygon(VERTEX *polygon, int *outcode)
{
	int or_outcode;
	int and_outcode;

	number_of_polygons_hither_clipped++;
	plane_clipped_first_vertex = NULL;
	plane_clipped_last_vertex = NULL;
	plane_clipped_current_vertex = polygon;
	plane_clipped_next_vertex = polygon->next_vertex;
	or_outcode = 0;
	and_outcode = ALL_OUTCODES;
	if (polygon->z >= clip_hither)
	{
		plane_clipped_first_vertex = polygon;
		plane_clipped_last_vertex = polygon;
		polygon->next_vertex = NULL;
		or_outcode |= polygon->outcode;
		and_outcode &= polygon->outcode;
	}
	while (plane_clipped_next_vertex)
	{
		if (!(plane_clipped_next_vertex->outcode & OUTCODE_HITHER))
		{
			or_outcode |= plane_clipped_next_vertex->outcode;
			and_outcode &= plane_clipped_next_vertex->outcode;
			if (plane_clipped_current_vertex->outcode & OUTCODE_HITHER)
			{
				insert_hither_specular_vertex(plane_clipped_current_vertex, plane_clipped_next_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
			plane_clipped_last_vertex->next_vertex = plane_clipped_next_vertex;
			plane_clipped_last_vertex = plane_clipped_next_vertex;
		}
		else
		{
			if (!(plane_clipped_current_vertex->outcode & OUTCODE_HITHER))
			{
				insert_hither_specular_vertex(plane_clipped_next_vertex, plane_clipped_current_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
		}
		plane_clipped_current_vertex = plane_clipped_next_vertex;
		plane_clipped_next_vertex = plane_clipped_next_vertex->next_vertex;
	}
	if ((plane_clipped_current_vertex->outcode & OUTCODE_HITHER) ^ (polygon->outcode & OUTCODE_HITHER))
	{
		if (plane_clipped_current_vertex->outcode & OUTCODE_HITHER)
			insert_hither_specular_vertex(plane_clipped_current_vertex, polygon);
		else
			insert_hither_specular_vertex(polygon, plane_clipped_current_vertex);
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (plane_clipped_last_vertex)
	{
		plane_clipped_last_vertex->next_vertex = NULL;
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (and_outcode || !plane_clipped_first_vertex)
		return NULL;
	*outcode = or_outcode;
	return plane_clipped_first_vertex;
}

// FUNCTION: 0x449920
VERTEX *yonder_clip_3d_specular_polygon(VERTEX *polygon, int *outcode)
{
	int or_outcode;
	int and_outcode;

	number_of_polygons_yonder_clipped++;
	plane_clipped_first_vertex = NULL;
	plane_clipped_last_vertex = NULL;
	plane_clipped_current_vertex = polygon;
	plane_clipped_next_vertex = polygon->next_vertex;
	or_outcode = 0;
	and_outcode = ALL_OUTCODES;
	if (polygon->z <= clip_yonder)
	{
		plane_clipped_first_vertex = polygon;
		plane_clipped_last_vertex = polygon;
		polygon->next_vertex = NULL;
		or_outcode |= polygon->outcode;
		and_outcode &= polygon->outcode;
	}
	while (plane_clipped_next_vertex)
	{
		if (!(plane_clipped_next_vertex->outcode & OUTCODE_YONDER))
		{
			or_outcode |= plane_clipped_next_vertex->outcode;
			and_outcode &= plane_clipped_next_vertex->outcode;
			if (plane_clipped_current_vertex->outcode & OUTCODE_YONDER)
			{
				insert_yonder_specular_vertex(plane_clipped_current_vertex, plane_clipped_next_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
			plane_clipped_last_vertex->next_vertex = plane_clipped_next_vertex;
			plane_clipped_last_vertex = plane_clipped_next_vertex;
		}
		else
		{
			if (!(plane_clipped_current_vertex->outcode & OUTCODE_YONDER))
			{
				insert_yonder_specular_vertex(plane_clipped_next_vertex, plane_clipped_current_vertex);
				or_outcode |= plane_clipped_last_vertex->outcode;
				and_outcode &= plane_clipped_last_vertex->outcode;
			}
		}
		plane_clipped_current_vertex = plane_clipped_next_vertex;
		plane_clipped_next_vertex = plane_clipped_next_vertex->next_vertex;
	}
	if ((plane_clipped_current_vertex->outcode & OUTCODE_YONDER) ^ (polygon->outcode & OUTCODE_YONDER))
	{
		if (plane_clipped_current_vertex->outcode & OUTCODE_YONDER)
			insert_yonder_specular_vertex(plane_clipped_current_vertex, polygon);
		else
			insert_yonder_specular_vertex(polygon, plane_clipped_current_vertex);
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (plane_clipped_last_vertex)
	{
		plane_clipped_last_vertex->next_vertex = NULL;
		or_outcode |= plane_clipped_last_vertex->outcode;
		and_outcode &= plane_clipped_last_vertex->outcode;
	}
	if (and_outcode || !plane_clipped_first_vertex)
		return NULL;
	*outcode = or_outcode;
	return plane_clipped_first_vertex;
}

// FUNCTION: 0x449af0
VERTEX *ground_clip_3d_polygon(VERTEX *polygon)
{
	plane_clipped_first_vertex = NULL;
	plane_clipped_last_vertex = NULL;
	plane_clipped_current_vertex = polygon;
	plane_clipped_next_vertex = polygon->next_vertex;
	if (!(polygon->y < 0.0f))
	{
		plane_clipped_first_vertex = polygon;
		plane_clipped_last_vertex = polygon;
		polygon->next_vertex = NULL;
	}
	while (plane_clipped_next_vertex)
	{
		if (!(plane_clipped_next_vertex->y < 0.0f))
		{
			if (plane_clipped_current_vertex->y < 0.0f)
				insert_ground_vertex(plane_clipped_current_vertex, plane_clipped_next_vertex);
			plane_clipped_last_vertex->next_vertex = plane_clipped_next_vertex;
			plane_clipped_last_vertex = plane_clipped_next_vertex;
		}
		else
		{
			if (!(plane_clipped_current_vertex->y < 0.0f))
				insert_ground_vertex(plane_clipped_next_vertex, plane_clipped_current_vertex);
		}
		plane_clipped_current_vertex = plane_clipped_next_vertex;
		plane_clipped_next_vertex = plane_clipped_next_vertex->next_vertex;
	}
	if ((plane_clipped_current_vertex->y < 0.0f) ^ (polygon->y < 0.0f))
	{
		if (plane_clipped_current_vertex->y < 0.0f)
			insert_ground_vertex(plane_clipped_current_vertex, polygon);
		else
			insert_ground_vertex(polygon, plane_clipped_current_vertex);
	}
	if (plane_clipped_last_vertex)
		plane_clipped_last_vertex->next_vertex = NULL;
	if (!plane_clipped_first_vertex)
		return NULL;
	return plane_clipped_first_vertex;
}

// FUNCTION: 0x449c40
void insert_hither_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	int fog;
	float red_value;
	float alpha_value;
	int alpha;
	float fog_value;
	int green_delta;
	int specular_delta;
	VERTEX *vertex;
	int specular;
	double t;
	float specular_value;
	int fog_delta;
	int alpha_delta;
	int blue;
	int red;
	float green_value;
	VERTEX *last;
	int green;
	int blue_delta;
	float blue_value;
	int red_delta;

	t = (clip_hither - vertex2->z) / (vertex2->z - vertex1->z);
	vertex = &clip_vertices[clip_3d_coord];
	*(int *)&vertex->z = *(int *)&clip_hither;
	*(int *)&vertex->q = *(int *)&clip_hither_reciprocal;
	clip_3d_coord++;
	fog = vertex2->fog;
	fog_delta = vertex2->fog - vertex1->fog;
	specular = vertex2->specular;
	specular_delta = vertex2->specular - vertex1->specular;
	alpha = vertex2->colour1.a;
	alpha_delta = vertex2->colour1.a - vertex1->colour1.a;
	red = vertex2->colour1.r;
	red_delta = vertex2->colour1.r - vertex1->colour1.r;
	green = vertex2->colour1.g;
	green_delta = vertex2->colour1.g - vertex1->colour1.g;
	blue = vertex2->colour1.b;
	blue_delta = vertex2->colour1.b - vertex1->colour1.b;
	last = plane_clipped_last_vertex;
	if (!last)
	{
		plane_clipped_first_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	else
	{
		last->next_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	vertex->x = (float)((vertex2->x - vertex1->x) * t) + vertex2->x;
	vertex->y = (float)((vertex2->y - vertex1->y) * t) + vertex2->y;
	alpha_value = (float)(alpha_delta * t) + alpha;
	fog_value = (float)(fog_delta * t) + fog;
	specular_value = (float)(specular_delta * t) + specular;
	red_value = (float)(red_delta * t) + red;
	green_value = (float)(green_delta * t) + green;
	blue_value = (float)(blue_delta * t) + blue;
	alpha_value += FLOAT_TO_INT_BIAS;
	fog_value += FLOAT_TO_INT_BIAS;
	specular_value += FLOAT_TO_INT_BIAS;
	red_value += FLOAT_TO_INT_BIAS;
	green_value += FLOAT_TO_INT_BIAS;
	blue_value += FLOAT_TO_INT_BIAS;
	alpha = FLOAT_BITS_TO_INT(alpha_value);
	fog = FLOAT_BITS_TO_INT(fog_value);
	specular = FLOAT_BITS_TO_INT(specular_value);
	red = FLOAT_BITS_TO_INT(red_value);
	green = FLOAT_BITS_TO_INT(green_value);
	blue = FLOAT_BITS_TO_INT(blue_value);
	vertex->fog = fog;
	vertex->specular = specular;
	vertex->colour1.a = alpha;
	vertex->colour1.r = red;
	vertex->colour1.g = green;
	vertex->colour1.b = blue;
	vertex->u = (float)((vertex2->u - vertex1->u) * t) + vertex2->u;
	vertex->v = (float)((vertex2->v - vertex1->v) * t) + vertex2->v;
	vertex->j = active_3d_environment->yorigin;
	vertex->i = vertex->x * vertex->q;
	vertex->j -= vertex->y * vertex->q;
	vertex->i += active_3d_environment->xorigin;
	vertex->outcode = generate_3d_outcode(vertex->i, vertex->j);
}

// FUNCTION: 0x449f30
void insert_yonder_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	int fog;
	float red_value;
	float alpha_value;
	int alpha;
	float fog_value;
	int green_delta;
	int specular_delta;
	VERTEX *vertex;
	int specular;
	double t;
	float specular_value;
	int fog_delta;
	int alpha_delta;
	int blue;
	int red;
	float green_value;
	VERTEX *last;
	int green;
	int blue_delta;
	float blue_value;
	int red_delta;

	t = (clip_yonder - vertex2->z) / (vertex2->z - vertex1->z);
	vertex = &clip_vertices[clip_3d_coord];
	*(int *)&vertex->z = *(int *)&clip_yonder;
	*(int *)&vertex->q = *(int *)&clip_yonder_reciprocal;
	clip_3d_coord++;
	fog = vertex2->fog;
	fog_delta = vertex2->fog - vertex1->fog;
	specular = vertex2->specular;
	specular_delta = vertex2->specular - vertex1->specular;
	alpha = vertex2->colour1.a;
	alpha_delta = vertex2->colour1.a - vertex1->colour1.a;
	red = vertex2->colour1.r;
	red_delta = vertex2->colour1.r - vertex1->colour1.r;
	green = vertex2->colour1.g;
	green_delta = vertex2->colour1.g - vertex1->colour1.g;
	blue = vertex2->colour1.b;
	blue_delta = vertex2->colour1.b - vertex1->colour1.b;
	last = plane_clipped_last_vertex;
	if (!last)
	{
		plane_clipped_first_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	else
	{
		last->next_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	vertex->x = (float)((vertex2->x - vertex1->x) * t) + vertex2->x;
	vertex->y = (float)((vertex2->y - vertex1->y) * t) + vertex2->y;
	alpha_value = (float)(alpha_delta * t) + alpha;
	fog_value = (float)(fog_delta * t) + fog;
	specular_value = (float)(specular_delta * t) + specular;
	red_value = (float)(red_delta * t) + red;
	green_value = (float)(green_delta * t) + green;
	blue_value = (float)(blue_delta * t) + blue;
	alpha_value += FLOAT_TO_INT_BIAS;
	fog_value += FLOAT_TO_INT_BIAS;
	specular_value += FLOAT_TO_INT_BIAS;
	red_value += FLOAT_TO_INT_BIAS;
	green_value += FLOAT_TO_INT_BIAS;
	blue_value += FLOAT_TO_INT_BIAS;
	alpha = FLOAT_BITS_TO_INT(alpha_value);
	fog = FLOAT_BITS_TO_INT(fog_value);
	specular = FLOAT_BITS_TO_INT(specular_value);
	red = FLOAT_BITS_TO_INT(red_value);
	green = FLOAT_BITS_TO_INT(green_value);
	blue = FLOAT_BITS_TO_INT(blue_value);
	vertex->fog = fog;
	vertex->specular = specular;
	vertex->colour1.a = alpha;
	vertex->colour1.r = red;
	vertex->colour1.g = green;
	vertex->colour1.b = blue;
	vertex->u = (float)((vertex2->u - vertex1->u) * t) + vertex2->u;
	vertex->v = (float)((vertex2->v - vertex1->v) * t) + vertex2->v;
	vertex->j = active_3d_environment->yorigin;
	vertex->i = vertex->x * vertex->q;
	vertex->j -= vertex->y * vertex->q;
	vertex->i += active_3d_environment->xorigin;
	vertex->outcode = generate_3d_outcode(vertex->i, vertex->j);
}

// FUNCTION: 0x44a220
void insert_hither_specular_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	int green2;
	int green;
	int red_delta;
	int specular_delta;
	float green_value;
	int alpha2_delta;
	float red2_value;
	int green2_delta;
	int alpha;
	float red_value;
	int green_delta;
	float specular_value;
	VERTEX *vertex;
	int specular;
	int red;
	double t;
	int blue_delta;
	int fog_delta;
	float fog_value;
	float alpha_value;
	int fog;
	int blue;
	VERTEX *last;
	float alpha2_value;
	int alpha2;
	int blue2;
	float green2_value;
	int alpha_delta;
	int red2;
	float blue2_value;
	int red2_delta;
	int blue2_delta;
	float blue_value;

	t = (clip_hither - vertex2->z) / (vertex2->z - vertex1->z);
	vertex = &clip_vertices[clip_3d_coord];
	*(int *)&vertex->z = *(int *)&clip_hither;
	*(int *)&vertex->q = *(int *)&clip_hither_reciprocal;
	clip_3d_coord++;
	fog = vertex2->fog;
	fog_delta = fog - vertex1->fog;
	specular = vertex2->specular;
	specular_delta = specular - vertex1->specular;
	alpha = vertex2->colour1.a;
	red = vertex2->colour1.r;
	green = vertex2->colour1.g;
	blue = vertex2->colour1.b;
	alpha_delta = alpha - vertex1->colour1.a;
	red_delta = red - vertex1->colour1.r;
	green_delta = green - vertex1->colour1.g;
	blue_delta = blue - vertex1->colour1.b;
	alpha2 = vertex2->colour2.a;
	red2 = vertex2->colour2.r;
	green2 = vertex2->colour2.g;
	blue2 = vertex2->colour2.b;
	alpha2_delta = alpha2 - vertex1->colour2.a;
	red2_delta = red2 - vertex1->colour2.r;
	green2_delta = green2 - vertex1->colour2.g;
	blue2_delta = blue2 - vertex1->colour2.b;
	last = plane_clipped_last_vertex;
	if (!last)
	{
		plane_clipped_first_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	else
	{
		last->next_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	vertex->x = (float)((vertex2->x - vertex1->x) * t) + vertex2->x;
	vertex->y = (float)((vertex2->y - vertex1->y) * t) + vertex2->y;
	fog_value = (float)(fog_delta * t) + fog;
	specular_value = (float)(specular_delta * t) + specular;
	alpha_value = (float)(alpha_delta * t) + alpha;
	red_value = (float)(red_delta * t) + red;
	green_value = (float)(green_delta * t) + green;
	blue_value = (float)(blue_delta * t) + blue;
	alpha2_value = (float)(alpha2_delta * t) + alpha2;
	red2_value = (float)(red2_delta * t) + red2;
	green2_value = (float)(green2_delta * t) + green2;
	blue2_value = (float)(blue2_delta * t) + blue2;
	fog_value += FLOAT_TO_INT_BIAS;
	specular_value += FLOAT_TO_INT_BIAS;
	alpha_value += FLOAT_TO_INT_BIAS;
	red_value += FLOAT_TO_INT_BIAS;
	green_value += FLOAT_TO_INT_BIAS;
	blue_value += FLOAT_TO_INT_BIAS;
	alpha2_value += FLOAT_TO_INT_BIAS;
	red2_value += FLOAT_TO_INT_BIAS;
	green2_value += FLOAT_TO_INT_BIAS;
	blue2_value += FLOAT_TO_INT_BIAS;
	fog = FLOAT_BITS_TO_INT(fog_value);
	specular = FLOAT_BITS_TO_INT(specular_value);
	alpha = FLOAT_BITS_TO_INT(alpha_value);
	red = FLOAT_BITS_TO_INT(red_value);
	green = FLOAT_BITS_TO_INT(green_value);
	blue = FLOAT_BITS_TO_INT(blue_value);
	alpha2 = FLOAT_BITS_TO_INT(alpha2_value);
	red2 = FLOAT_BITS_TO_INT(red2_value);
	green2 = FLOAT_BITS_TO_INT(green2_value);
	blue2 = FLOAT_BITS_TO_INT(blue2_value);
	vertex->fog = fog;
	vertex->specular = specular;
	vertex->colour1.a = alpha;
	vertex->colour1.r = red;
	vertex->colour1.g = green;
	vertex->colour1.b = blue;
	vertex->colour2.a = alpha2;
	vertex->colour2.r = red2;
	vertex->colour2.g = green2;
	vertex->colour2.b = blue2;
	vertex->u = (float)((vertex2->u - vertex1->u) * t) + vertex2->u;
	vertex->v = (float)((vertex2->v - vertex1->v) * t) + vertex2->v;
	vertex->u2 = (float)((vertex2->u2 - vertex1->u2) * t) + vertex2->u2;
	vertex->v2 = (float)((vertex2->v2 - vertex1->v2) * t) + vertex2->v2;
	vertex->j = active_3d_environment->yorigin;
	vertex->i = vertex->x * vertex->q;
	vertex->j -= vertex->y * vertex->q;
	vertex->i += active_3d_environment->xorigin;
	vertex->outcode = generate_3d_outcode(vertex->i, vertex->j);
}

// FUNCTION: 0x44a710
void insert_yonder_specular_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	int green2;
	int green;
	int red_delta;
	int specular_delta;
	float green_value;
	int alpha2_delta;
	float red2_value;
	int green2_delta;
	int alpha;
	float red_value;
	int green_delta;
	float specular_value;
	VERTEX *vertex;
	int specular;
	int red;
	double t;
	int blue_delta;
	int fog_delta;
	float fog_value;
	float alpha_value;
	int fog;
	int blue;
	VERTEX *last;
	float alpha2_value;
	int alpha2;
	int blue2;
	float green2_value;
	int alpha_delta;
	int red2;
	float blue2_value;
	int red2_delta;
	int blue2_delta;
	float blue_value;

	t = (clip_yonder - vertex2->z) / (vertex2->z - vertex1->z);
	vertex = &clip_vertices[clip_3d_coord];
	*(int *)&vertex->z = *(int *)&clip_yonder;
	*(int *)&vertex->q = *(int *)&clip_yonder_reciprocal;
	clip_3d_coord++;
	fog = vertex2->fog;
	fog_delta = fog - vertex1->fog;
	specular = vertex2->specular;
	specular_delta = specular - vertex1->specular;
	alpha = vertex2->colour1.a;
	red = vertex2->colour1.r;
	green = vertex2->colour1.g;
	blue = vertex2->colour1.b;
	alpha_delta = alpha - vertex1->colour1.a;
	red_delta = red - vertex1->colour1.r;
	green_delta = green - vertex1->colour1.g;
	blue_delta = blue - vertex1->colour1.b;
	alpha2 = vertex2->colour2.a;
	red2 = vertex2->colour2.r;
	green2 = vertex2->colour2.g;
	blue2 = vertex2->colour2.b;
	alpha2_delta = alpha2 - vertex1->colour2.a;
	red2_delta = red2 - vertex1->colour2.r;
	green2_delta = green2 - vertex1->colour2.g;
	blue2_delta = blue2 - vertex1->colour2.b;
	last = plane_clipped_last_vertex;
	if (!last)
	{
		plane_clipped_first_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	else
	{
		last->next_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	vertex->x = (float)((vertex2->x - vertex1->x) * t) + vertex2->x;
	vertex->y = (float)((vertex2->y - vertex1->y) * t) + vertex2->y;
	fog_value = (float)(fog_delta * t) + fog;
	specular_value = (float)(specular_delta * t) + specular;
	alpha_value = (float)(alpha_delta * t) + alpha;
	red_value = (float)(red_delta * t) + red;
	green_value = (float)(green_delta * t) + green;
	blue_value = (float)(blue_delta * t) + blue;
	alpha2_value = (float)(alpha2_delta * t) + alpha2;
	red2_value = (float)(red2_delta * t) + red2;
	green2_value = (float)(green2_delta * t) + green2;
	blue2_value = (float)(blue2_delta * t) + blue2;
	fog_value += FLOAT_TO_INT_BIAS;
	specular_value += FLOAT_TO_INT_BIAS;
	alpha_value += FLOAT_TO_INT_BIAS;
	red_value += FLOAT_TO_INT_BIAS;
	green_value += FLOAT_TO_INT_BIAS;
	blue_value += FLOAT_TO_INT_BIAS;
	alpha2_value += FLOAT_TO_INT_BIAS;
	red2_value += FLOAT_TO_INT_BIAS;
	green2_value += FLOAT_TO_INT_BIAS;
	blue2_value += FLOAT_TO_INT_BIAS;
	fog = FLOAT_BITS_TO_INT(fog_value);
	specular = FLOAT_BITS_TO_INT(specular_value);
	alpha = FLOAT_BITS_TO_INT(alpha_value);
	red = FLOAT_BITS_TO_INT(red_value);
	green = FLOAT_BITS_TO_INT(green_value);
	blue = FLOAT_BITS_TO_INT(blue_value);
	alpha2 = FLOAT_BITS_TO_INT(alpha2_value);
	red2 = FLOAT_BITS_TO_INT(red2_value);
	green2 = FLOAT_BITS_TO_INT(green2_value);
	blue2 = FLOAT_BITS_TO_INT(blue2_value);
	vertex->fog = fog;
	vertex->specular = specular;
	vertex->colour1.a = alpha;
	vertex->colour1.r = red;
	vertex->colour1.g = green;
	vertex->colour1.b = blue;
	vertex->colour2.a = alpha2;
	vertex->colour2.r = red2;
	vertex->colour2.g = green2;
	vertex->colour2.b = blue2;
	vertex->u = (float)((vertex2->u - vertex1->u) * t) + vertex2->u;
	vertex->v = (float)((vertex2->v - vertex1->v) * t) + vertex2->v;
	vertex->u2 = (float)((vertex2->u2 - vertex1->u2) * t) + vertex2->u2;
	vertex->v2 = (float)((vertex2->v2 - vertex1->v2) * t) + vertex2->v2;
	vertex->j = active_3d_environment->yorigin;
	vertex->i = vertex->x * vertex->q;
	vertex->j -= vertex->y * vertex->q;
	vertex->i += active_3d_environment->xorigin;
	vertex->outcode = generate_3d_outcode(vertex->i, vertex->j);
}

// FUNCTION: 0x44ac00
void insert_ground_vertex(VERTEX *vertex1, VERTEX *vertex2)
{
	double t = -vertex2->y / (vertex2->y - vertex1->y);
	VERTEX *vertex = &clip_vertices[clip_3d_coord];
	int result;
	float value;
	float end;
	float start;

	if (!plane_clipped_last_vertex)
	{
		plane_clipped_first_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	else
	{
		plane_clipped_last_vertex->next_vertex = vertex;
		plane_clipped_last_vertex = vertex;
	}
	clip_3d_coord++;
	vertex->x = (vertex2->x - vertex1->x) * t + vertex2->x;
	vertex->y = 0.0f;
	vertex->z = (vertex2->z - vertex1->z) * t + vertex2->z;
	start = vertex1->colour1.r;
	end = vertex2->colour1.r;
	value = (end - start) * t;
	value += end;
	float_to_int(value, &result);
	vertex->colour1.r = result;
	start = vertex1->colour1.g;
	end = vertex2->colour1.g;
	value = (end - start) * t;
	value += end;
	float_to_int(value, &result);
	vertex->colour1.g = result;
	start = vertex1->colour1.b;
	end = vertex2->colour1.b;
	value = (end - start) * t;
	value += end;
	float_to_int(value, &result);
	vertex->colour1.b = result;
	vertex->u = (vertex2->u - vertex1->u) * t + vertex2->u;
	vertex->v = (vertex2->v - vertex1->v) * t + vertex2->v;
}
