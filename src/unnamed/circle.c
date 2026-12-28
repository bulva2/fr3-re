/* Object 47 (original file name unknown): circles and elliptical arcs, drawn on a locked 2D surface or as Direct3D primitives. Names are
   ours. Nothing in the game calls these functions. */

#include <stddef.h>
#include <math.h>
#include <fpu.h>
#include <rgb.h>
#include <vector.h>
#include <vertex.h>
#include <clip.h>
#include <d3dvert.h>
#include <line.h>

#define PI 3.14159265359f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

extern UI_PIXEL_VIEWPORT ui_pixel_viewport;
extern void *active_screen;
extern unsigned int fill_pattern[32];
extern char *get_screen_data(void *surface);
extern int get_screen_pitch(void *surface);
extern int get_screen_bytes_per_pixel(void *surface);
extern unsigned short get_screen_pixel_from_colour(RGB_COLOUR colour);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_flat_shading(void);
extern void set_d3d_zbuffer_test(int function);
extern void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern D3D_VERTEX *allocate_line_vertices(void);
extern void add_line_indices(void);

/* One pixel of the locked surface. */
#define PLOT(type, i, j) (((type *)((j) * pitch + bits))[i] = pixel)

#define PLOT_CLIPPED(type, i, j) \
	{ \
		int px = (i); \
		int py = (j); \
		if (px >= ui_pixel_viewport.x1 && py >= ui_pixel_viewport.y1 && px <= ui_pixel_viewport.x2 && py <= ui_pixel_viewport.y2) \
			PLOT(type, px, py); \
	}

#define PLOT_CIRCLE(plot, type) \
	plot(type, centre_x + x, centre_y + y); \
	plot(type, centre_x + x, centre_y - y); \
	plot(type, centre_x - x, centre_y + y); \
	plot(type, centre_x - x, centre_y - y); \
	plot(type, centre_x + y, centre_y + x); \
	plot(type, centre_x + y, centre_y - x); \
	plot(type, centre_x - y, centre_y + x); \
	plot(type, centre_x - y, centre_y - x)

/* Bresenham's circle: one step in x. */
#define STEP_CIRCLE \
	if (error < 0) \
		error += 4 * x + 6; \
	else \
	{ \
		error += 4 * (x - y) + 10; \
		y--; \
	} \
	x++

/* A row of the filled circle, where the fill pattern has a bit set. The locals are the loop's. */
#define FILL_ROW(type) \
	line = bits + pitch * row; \
	for (i = left; i <= right; i++) \
		if ((1 << (31 - (i & 31))) & fill_pattern[row & 31]) \
			((type *)line)[i] = pixel

/* The two rows j above and below the centre, i pixels to both sides. */
#define FILL_ROWS(type, i_radius, j_radius) \
	left = centre_x - i_radius; \
	right = centre_x + i_radius; \
	row = centre_y + j_radius; \
	FILL_ROW(type); \
	row = centre_y - j_radius; \
	FILL_ROW(type)

#define FILL_ROW_CLIPPED(type) \
	if (row >= ui_pixel_viewport.y1 && row <= ui_pixel_viewport.y2) \
	{ \
		FILL_ROW(type); \
	}

#define FILL_ROWS_CLIPPED(type, i_radius, j_radius) \
	left = centre_x - i_radius; \
	right = centre_x + i_radius; \
	if (!(right < ui_pixel_viewport.x1 || left > ui_pixel_viewport.x2)) \
	{ \
		left = CLAMP(left, ui_pixel_viewport.x1, ui_pixel_viewport.x2); \
		right = CLAMP(right, ui_pixel_viewport.x1, ui_pixel_viewport.x2); \
		row = centre_y + j_radius; \
		FILL_ROW_CLIPPED(type) \
		row = centre_y - j_radius; \
		FILL_ROW_CLIPPED(type) \
	}

// FUNCTION: 0x40fe70
void draw_pixel_circle(float fx, float fy, float fradius, RGB_COLOUR colour)
{
	int centre_x;
	int centre_y;
	int radius;
	int xmin;
	int ymin;
	int xmax;
	int ymax;
	int pitch;
	int x;
	int y;
	int error;
	char *bits;

	if (get_screen_bytes_per_pixel(active_screen) == 2)
	{
		unsigned short pixel;

		float_to_int(fx, &centre_x);
		float_to_int(fy, &centre_y);
		float_to_int(fradius, &radius);
		xmin = centre_x - radius;
		if (xmin > ui_pixel_viewport.x2)
			return;
		ymin = centre_y - radius;
		if (ymin > ui_pixel_viewport.y2)
			return;
		xmax = centre_x + radius;
		if (xmax < ui_pixel_viewport.x1)
			return;
		ymax = centre_y + radius;
		if (ymax < ui_pixel_viewport.y1)
			return;
		pixel = get_screen_pixel_from_colour(colour);
		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		x = 0;
		y = radius;
		error = 3 - 2 * radius;
		if (xmin >= ui_pixel_viewport.x1 && ymin >= ui_pixel_viewport.y1 && xmax <= ui_pixel_viewport.x2 && ymax <= ui_pixel_viewport.y2)
		{
			while (x <= y)
			{
				PLOT_CIRCLE(PLOT, unsigned short);
				STEP_CIRCLE;
			}
		}
		else
		{
			while (x <= y)
			{
				PLOT_CIRCLE(PLOT_CLIPPED, unsigned short);
				STEP_CIRCLE;
			}
		}
	}
	else
	{
		unsigned int pixel;

		float_to_int(fx, &centre_x);
		float_to_int(fy, &centre_y);
		float_to_int(fradius, &radius);
		xmin = centre_x - radius;
		if (xmin > ui_pixel_viewport.x2)
			return;
		ymin = centre_y - radius;
		if (ymin > ui_pixel_viewport.y2)
			return;
		xmax = centre_x + radius;
		if (xmax < ui_pixel_viewport.x1)
			return;
		ymax = centre_y + radius;
		if (ymax < ui_pixel_viewport.y1)
			return;
		pixel = get_screen_pixel_from_colour(colour);
		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		x = 0;
		y = radius;
		error = 3 - 2 * radius;
		if (xmin >= ui_pixel_viewport.x1 && ymin >= ui_pixel_viewport.y1 && xmax <= ui_pixel_viewport.x2 && ymax <= ui_pixel_viewport.y2)
		{
			while (x <= y)
			{
				PLOT_CIRCLE(PLOT, unsigned int);
				STEP_CIRCLE;
			}
		}
		else
		{
			while (x <= y)
			{
				PLOT_CIRCLE(PLOT_CLIPPED, unsigned int);
				STEP_CIRCLE;
			}
		}
	}
}

// FUNCTION: 0x410c00
void fill_pattern_circle(float fx, float fy, float fradius, RGB_COLOUR colour)
{
	int centre_x;
	int centre_y;
	int radius;
	int xmin;
	int ymin;
	int xmax;
	int ymax;
	int pitch;
	int x;
	int y;
	int error;
	char *bits;

	if (get_screen_bytes_per_pixel(active_screen) == 2)
	{
		unsigned short pixel;

		float_to_int(fx, &centre_x);
		float_to_int(fy, &centre_y);
		float_to_int(fradius, &radius);
		xmin = centre_x - radius;
		if (xmin > ui_pixel_viewport.x2)
			return;
		ymin = centre_y - radius;
		if (ymin > ui_pixel_viewport.y2)
			return;
		xmax = centre_x + radius;
		if (xmax < ui_pixel_viewport.x1)
			return;
		ymax = centre_y + radius;
		if (ymax < ui_pixel_viewport.y1)
			return;
		pixel = get_screen_pixel_from_colour(colour);
		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		x = 0;
		y = radius;
		error = 3 - 2 * radius;
		if (xmin >= ui_pixel_viewport.x1 && xmax <= ui_pixel_viewport.x2 && ymin >= ui_pixel_viewport.y1 && ymax <= ui_pixel_viewport.y2)
		{
			while (x <= y)
			{
				int i;
				int left;
				int right;
				int row;
				char *line;

				FILL_ROWS(unsigned short, x, y);
				FILL_ROWS(unsigned short, y, x);
				STEP_CIRCLE;
			}
		}
		else
		{
			while (x <= y)
			{
				int i;
				int left;
				int right;
				int row;
				char *line;

				FILL_ROWS_CLIPPED(unsigned short, x, y)
				FILL_ROWS_CLIPPED(unsigned short, y, x)
				STEP_CIRCLE;
			}
		}
	}
	else
	{
		unsigned int pixel;

		float_to_int(fx, &centre_x);
		float_to_int(fy, &centre_y);
		float_to_int(fradius, &radius);
		xmin = centre_x - radius;
		if (xmin > ui_pixel_viewport.x2)
			return;
		ymin = centre_y - radius;
		if (ymin > ui_pixel_viewport.y2)
			return;
		xmax = centre_x + radius;
		if (xmax < ui_pixel_viewport.x1)
			return;
		ymax = centre_y + radius;
		if (ymax < ui_pixel_viewport.y1)
			return;
		pixel = get_screen_pixel_from_colour(colour);
		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		x = 0;
		y = radius;
		error = 3 - 2 * radius;
		if (xmin >= ui_pixel_viewport.x1 && xmax <= ui_pixel_viewport.x2 && ymin >= ui_pixel_viewport.y1 && ymax <= ui_pixel_viewport.y2)
		{
			while (x <= y)
			{
				int i;
				int left;
				int right;
				int row;
				char *line;

				FILL_ROWS(unsigned int, x, y);
				FILL_ROWS(unsigned int, y, x);
				STEP_CIRCLE;
			}
		}
		else
		{
			while (x <= y)
			{
				int i;
				int left;
				int right;
				int row;
				char *line;

				FILL_ROWS_CLIPPED(unsigned int, x, y)
				FILL_ROWS_CLIPPED(unsigned int, y, x)
				STEP_CIRCLE;
			}
		}
	}
}

// FUNCTION: 0x411900
void draw_filled_circle(float x, float y, float radius, int number_of_segments, RGB_COLOUR colour)
{
	float step;
	float angle;
	float dy;
	float x1;
	float y1;
	float x2;
	float y2;
	RGB_COLOUR specular;
	VERTEX vertices[3];

	step = 2.0f * PI / number_of_segments;
	if (colour.a != 0xff)
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	else
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_flat_shading();
	set_d3d_zbuffer_test(0);
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	x2 = x;
	y2 = y + radius;
	for (angle = step; angle < 2.0f * PI; angle += step)
	{
		VERTEX *polygon;
		int and_code;
		int or_code;

		x1 = x2;
		y1 = y2;
		dy = (float)cos(angle) * radius;
		x2 = x + (float)sin(angle) * radius;
		y2 = y + dy;
		vertices[0].i = x;
		vertices[0].j = y;
		vertices[1].i = x2;
		vertices[1].j = y2;
		vertices[2].i = x1;
		vertices[2].j = y1;
		vertices[0].q = 0.1f;
		vertices[0].z = 10.0f;
		vertices[1].q = 0.1f;
		vertices[1].z = 10.0f;
		vertices[2].q = 0.1f;
		vertices[2].z = 10.0f;
		vertices[0].next_vertex = &vertices[1];
		vertices[1].next_vertex = &vertices[2];
		vertices[2].next_vertex = NULL;
		vertices[0].outcode = generate_2d_outcode(vertices[0].i, vertices[0].j);
		vertices[1].outcode = generate_2d_outcode(vertices[1].i, vertices[1].j);
		vertices[2].outcode = generate_2d_outcode(vertices[2].i, vertices[2].j);
		and_code = or_code = vertices[0].outcode;
		or_code |= vertices[1].outcode;
		and_code &= vertices[1].outcode;
		or_code |= vertices[2].outcode;
		and_code &= vertices[2].outcode;
		if (!and_code)
		{
			polygon = vertices;
			if (or_code)
			{
				clip_3d_coord = 0;
				polygon = clip_3d_polygon(polygon, or_code);
			}
			if (polygon)
				draw_flat_polygon(polygon, *(unsigned long *)&colour, *(unsigned long *)&specular);
		}
	}
}

// FUNCTION: 0x411ae0
void draw_circle(float x, float y, float radius, int number_of_segments, RGB_COLOUR colour)
{
	float x1;
	float y1;
	float x2;
	float y2;
	float dy;
	float angle;
	float step;
	RGB_COLOUR specular;
	VERTEX vertices[2];

	step = 2.0f * PI / number_of_segments;
	if (colour.a != 0xff)
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	else
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_flat_shading();
	set_d3d_zbuffer_test(0);
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	x2 = x;
	y2 = y + radius;
	for (angle = step; angle < 2.0f * PI; angle += step)
	{
		VERTEX *polygon;
		int and_code;
		int or_code;

		x1 = x2;
		y1 = y2;
		dy = (float)cos(angle) * radius;
		x2 = x + (float)sin(angle) * radius;
		y2 = y + dy;
		vertices[0].i = x2;
		vertices[0].j = y2;
		vertices[1].i = x1;
		vertices[1].j = y1;
		vertices[0].q = 0.1f;
		vertices[0].z = 10.0f;
		vertices[1].q = 0.1f;
		vertices[1].z = 10.0f;
		vertices[0].next_vertex = &vertices[1];
		vertices[1].next_vertex = NULL;
		vertices[0].outcode = generate_2d_outcode(vertices[0].i, vertices[0].j);
		vertices[1].outcode = generate_2d_outcode(vertices[1].i, vertices[1].j);
		and_code = or_code = vertices[0].outcode;
		or_code |= vertices[1].outcode;
		and_code &= vertices[1].outcode;
		if (!and_code)
		{
			polygon = vertices;
			if (or_code)
			{
				clip_3d_coord = 0;
				polygon = clip_3d_polygon(polygon, or_code);
			}
			if (polygon)
			{
				D3D_VERTEX *line = allocate_line_vertices();
				VERTEX *next = polygon->next_vertex;

				line[0].x = next->i;
				line[0].y = next->j;
				line[0].rhw = 0.1f;
				line[0].z = 0.1f;
				line[0].diffuse = *(unsigned long *)&colour;
				line[0].specular = *(unsigned long *)&specular;
				line[1].x = polygon->i;
				line[1].y = polygon->j;
				line[1].rhw = 0.1f;
				line[1].z = 0.1f;
				line[1].diffuse = *(unsigned long *)&colour;
				line[1].specular = *(unsigned long *)&specular;
				add_line_indices();
			}
		}
	}
}

/* The elliptical arc inside a parallelogram: start and end are the points where it touches two sides, corner is the one between them.
   Each step turns by step radians, sweep is the length of the arc and offset where on the ellipse it begins. This looks like Van Aken and
   Simar's parametric elliptical arc algorithm, but there the terms with vx and vy are subtracted from the scaled ux and uy, here they
   stand inside the root (the original does this too). At least one line is drawn. */
// FUNCTION: 0x411cc0
void draw_parallelogram_arc(VECTOR *start, VECTOR *end, VECTOR *corner, float step, float sweep, float offset, RGB_COLOUR colour)
{
	int i;
	VERTEX vertices[2];
	RGB_COLOUR specular;
	float centre_x;
	float centre_y;
	float x1;
	float y1;
	float x2;
	float y2;
	float vx;
	float vy;
	float ux;
	float uy;
	int number_of_steps;
	int first_step;

	if (colour.a != 0xff)
		set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
	else
		set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
	set_d3d_flat_shading();
	set_d3d_zbuffer_test(0);
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 0xff;
	vx = corner->x - end->x;
	vy = corner->y - end->y;
	ux = corner->x - start->x;
	uy = corner->y - start->y;
	centre_x = start->x - vx;
	centre_y = start->y - vy;
	ux *= (float)sqrt(1.0f - 0.25f * step * step - 0.5f * vx * step);
	uy *= (float)sqrt(1.0f - 0.25f * step * step - 0.5f * vy * step);
	sweep = CLAMP(sweep, 0.0f, 2.0f * PI);
	number_of_steps = (int)(float)floor(sweep / step);
	first_step = (int)(float)floor((offset + 1.5f * PI) / step);
	for (i = 0; i < first_step; i++)
	{
		ux -= vx * step;
		uy -= vy * step;
		vx += ux * step;
		vy += uy * step;
	}
	i = 0;
	do
	{
		VERTEX *polygon;
		int and_code;
		int or_code;

		x1 = vx + centre_x;
		y1 = vy + centre_y;
		ux -= vx * step;
		uy -= vy * step;
		vx += ux * step;
		vy += uy * step;
		x2 = vx + centre_x;
		y2 = vy + centre_y;
		vertices[0].i = x2;
		vertices[0].j = y2;
		vertices[1].i = x1;
		vertices[1].j = y1;
		vertices[0].q = 0.1f;
		vertices[0].z = 10.0f;
		vertices[1].q = 0.1f;
		vertices[1].z = 10.0f;
		vertices[0].next_vertex = &vertices[1];
		vertices[1].next_vertex = NULL;
		vertices[0].outcode = generate_2d_outcode(vertices[0].i, vertices[0].j);
		vertices[1].outcode = generate_2d_outcode(vertices[1].i, vertices[1].j);
		and_code = or_code = vertices[0].outcode;
		or_code |= vertices[1].outcode;
		and_code &= vertices[1].outcode;
		if (!and_code)
		{
			polygon = vertices;
			if (or_code)
			{
				clip_3d_coord = 0;
				polygon = clip_3d_polygon(polygon, or_code);
			}
			if (polygon)
			{
				D3D_VERTEX *line = allocate_line_vertices();
				VERTEX *next = polygon->next_vertex;

				line[0].x = next->i;
				line[0].y = next->j;
				line[0].rhw = 0.1f;
				line[0].z = 0.1f;
				line[0].diffuse = *(unsigned long *)&colour;
				line[0].specular = *(unsigned long *)&specular;
				line[1].x = polygon->i;
				line[1].y = polygon->j;
				line[1].rhw = 0.1f;
				line[1].z = 0.1f;
				line[1].diffuse = *(unsigned long *)&colour;
				line[1].specular = *(unsigned long *)&specular;
				add_line_indices();
			}
		}
		i++;
	}
	while (i < number_of_steps);
}

// FUNCTION: 0x412010
void draw_ellipse_arc(VECTOR *centre, float x_radius, float y_radius, float sweep, float offset, RGB_COLOUR colour)
{
	VECTOR start;
	VECTOR end;
	VECTOR corner;
	float step;

	start.x = centre->x;
	start.y = centre->y;
	start.z = centre->z;
	start.w = centre->w;
	start.y += y_radius;
	end.x = centre->x;
	end.y = centre->y;
	end.z = centre->z;
	end.w = centre->w;
	end.x += x_radius;
	corner.x = end.x;
	corner.y = end.y;
	corner.z = end.z;
	corner.w = end.w;
	corner.y = start.y;
	step = 1.0f / (y_radius + x_radius);
	draw_parallelogram_arc(&start, &end, &corner, step, sweep, offset, colour);
}
