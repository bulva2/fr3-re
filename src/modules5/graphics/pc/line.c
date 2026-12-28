/* \modules5\graphics\pc\line.c (FR2 and TIR have the same file for PS2; the exe has no path for this one): lines drawn into the locked 2D
   surface, or with Direct3D when nothing is locked, and clipping of lines to the viewport. Names are FR2's; the ones it doesn't have are
   ours. Original range 0x418c50-0x41a84c. */

#include <stddef.h>
#include <fpu.h>
#include <ui_sys.h>
#include <clip.h>
#include <screen.h>
#include <d3dvert.h>
#include <line.h>

#define MAXIMUM_LINE_VERTICES 96

/* known members only */
struct TEXTURE
{
	char unknown_0[0x1c];
	void *d3d_texture;
};

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

#define D3DRS_ZWRITEENABLE 0xe
#define D3DRS_SRCBLEND 0x13
#define D3DRS_DESTBLEND 0x14
#define D3DRS_ALPHABLENDENABLE 0x1b
#define D3DRS_SPECULARENABLE 0x1d

#define D3DCOLOR_ARGB(a, r, g, b) ((unsigned long)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))

#define VECTOR_COPY(result, a) ((result).x = (a).x, (result).y = (a).y, (result).z = (a).z, (result).w = (a).w)
#define VECTOR_ADD(result, a, b) ((result).x = (a).x + (b).x, (result).y = (a).y + (b).y, (result).z = (a).z + (b).z, \
	(result).w = (a).w + (b).w)
#define VECTOR_SUBTRACT(result, a, b) ((result).x = (a).x - (b).x, (result).y = (a).y - (b).y, (result).z = (a).z - (b).z, \
	(result).w = (a).w - (b).w)
#define VECTOR_ADD_SCALED(result, a, b, scale) ((result).x = (a).x + (b).x * (scale), (result).y = (a).y + (b).y * (scale), \
	(result).z = (a).z + (b).z * (scale), (result).w = (a).w + (b).w * (scale))

/* uses the caller's bits, pitch and pixel */
#define PUT_PIXEL(type, x, y) (((type *)((y) * pitch + bits))[x] = pixel)

extern int d3d_scene_begun;
extern void *active_screen;
extern double depth_add;
extern double depth_centre;
extern double depth_maximum;
extern UI_PIXEL_VIEWPORT ui_pixel_viewport;

extern unsigned char *get_screen_data(void *screen);
extern int get_screen_pitch(void *screen);
extern int get_screen_bytes_per_pixel(void *screen);
extern int get_screen_locked(void *screen);
extern unsigned short get_screen_pixel_from_colour(RGB_COLOUR colour);
extern D3D_VERTEX *allocate_line_vertices(void);
extern void add_line_indices(void);
extern void draw_flat_polygon(VERTEX *polygon, unsigned long colour, unsigned long specular);
extern void draw_vertex_list(VERTEX *polygon);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_render_state(int state, unsigned long value);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_texture_stage_state(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);

// FUNCTION: 0x418c50
void draw_line(float x1, float y1, float x2, float y2, RGB_COLOUR col)
{
	if (get_screen_locked(active_screen))
	{
		int ix1;
		int ady;
		int error;
		int pitch;
		unsigned char *bits;
		int iy1;
		int ix2;
		int iy2;
		int dx;

		if (get_screen_bytes_per_pixel(active_screen) == 2)
		{
			unsigned short pixel = get_screen_pixel_from_colour(col);
			int dy;

			bits = get_screen_data(active_screen);
			pitch = get_screen_pitch(active_screen);
			float_to_int(x1, &ix1);
			float_to_int(y1, &iy1);
			float_to_int(x2, &ix2);
			float_to_int(y2, &iy2);
			dx = ix2 - ix1;
			dy = iy2 - iy1;
			if (dx < 0)
			{
				dx = -dx;
				ady = dy;
				if (dy < 0)
				{
					ady = -ady;
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 >= ix2; ix1--)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1--;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 >= iy2; iy1--)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1--;
							}
						}
					}
				}
				else
				{
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 >= ix2; ix1--)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1++;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 <= iy2; iy1++)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1--;
							}
						}
					}
				}
			}
			else
			{
				ady = dy;
				if (dy < 0)
				{
					ady = -ady;
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 <= ix2; ix1++)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1--;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 >= iy2; iy1--)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1++;
							}
						}
					}
				}
				else
				{
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 <= ix2; ix1++)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1++;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 <= iy2; iy1++)
						{
							PUT_PIXEL(unsigned short, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1++;
							}
						}
					}
				}
			}
		}
		else
		{
			unsigned int pixel = get_screen_pixel_from_colour(col);
			int dy;

			bits = get_screen_data(active_screen);
			pitch = get_screen_pitch(active_screen);
			float_to_int(x1, &ix1);
			float_to_int(y1, &iy1);
			float_to_int(x2, &ix2);
			float_to_int(y2, &iy2);
			dx = ix2 - ix1;
			dy = iy2 - iy1;
			if (dx < 0)
			{
				dx = -dx;
				ady = dy;
				if (dy < 0)
				{
					ady = -ady;
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 >= ix2; ix1--)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1--;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 >= iy2; iy1--)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1--;
							}
						}
					}
				}
				else
				{
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 >= ix2; ix1--)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1++;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 <= iy2; iy1++)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1--;
							}
						}
					}
				}
			}
			else
			{
				ady = dy;
				if (dy < 0)
				{
					ady = -ady;
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 <= ix2; ix1++)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1--;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 >= iy2; iy1--)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1++;
							}
						}
					}
				}
				else
				{
					if (dx > ady)
					{
						error = (dx + 1) >> 1;
						for (; ix1 <= ix2; ix1++)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= ady;
							if (error <= 0)
							{
								iy1++;
								error += dx;
							}
						}
					}
					else
					{
						error = (ady + 1) >> 1;
						for (; iy1 <= iy2; iy1++)
						{
							PUT_PIXEL(unsigned int, ix1, iy1);
							error -= dx;
							if (error <= 0)
							{
								error += ady;
								ix1++;
							}
						}
					}
				}
			}
		}
	}
	else if (d3d_scene_begun)
	{
		int ix1;
		int iy1;
		int ix2;
		int iy2;
		VERTEX vertices[2];
		VERTEX *polygon;
		int or_code;
		int and_code;

		float_to_int(x1, &ix1);
		float_to_int(y1, &iy1);
		float_to_int(x2, &ix2);
		float_to_int(y2, &iy2);
		vertices[0].i = ix1;
		vertices[0].j = iy1;
		vertices[0].q = 0.1f;
		vertices[0].z = 10.0f;
		vertices[0].outcode = generate_2d_outcode(x1, y1);
		vertices[0].next_vertex = &vertices[1];
		vertices[1].i = ix2;
		vertices[1].j = iy2;
		vertices[1].q = 0.1f;
		vertices[1].z = 10.0f;
		vertices[1].outcode = generate_2d_outcode(x2, y2);
		vertices[1].next_vertex = NULL;
		and_code = vertices[0].outcode;
		or_code = vertices[0].outcode;
		or_code |= vertices[1].outcode;
		and_code &= vertices[1].outcode;
		polygon = vertices;
		if (!and_code)
		{
			if (or_code)
			{
				clip_3d_coord = 0;
				polygon = clip_3d_polygon(vertices, (unsigned char)or_code);
			}
			if (polygon)
			{
				RGB_COLOUR colour;
				RGB_COLOUR specular;
				D3D_VERTEX *line;
				VERTEX *next;

				colour.r = col.r;
				colour.g = col.g;
				colour.b = col.b;
				colour.a = col.a;
				specular.r = 0;
				specular.g = 0;
				specular.b = 0;
				specular.a = 255;
				if (colour.a == 255)
					set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
				else
					set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
				set_d3d_render_state(D3DRS_SPECULARENABLE, 0);
				set_d3d_texture_stage_state(0, 1, 1);
				line = allocate_line_vertices();
				next = polygon->next_vertex;
				line[0].x = polygon->i;
				line[0].y = polygon->j;
				line[0].rhw = 0.1f;
				line[0].z = 0.1f;
				line[0].diffuse = *(unsigned long *)&colour;
				line[0].specular = *(unsigned long *)&specular;
				line[1].x = next->i;
				line[1].y = next->j;
				line[1].rhw = 0.1f;
				line[1].z = 0.1f;
				line[1].diffuse = *(unsigned long *)&colour;
				line[1].specular = *(unsigned long *)&specular;
				add_line_indices();
			}
		}
	}
}

// FUNCTION: 0x419510
void draw_line_virtual(float x1, float y1, float x2, float y2, RGB_COLOUR col)
{
	float vx1 = get_screen_width(main_screen) * x1;
	float vy1 = get_screen_height(main_screen) * y1;
	float vx2 = get_screen_width(main_screen) * x2;
	float vy2 = get_screen_height(main_screen) * y2;

	draw_line(vx1, vy1, vx2, vy2, col);
}

/* A rectangle, fitted to the viewport */
// FUNCTION: 0x419590
void draw_thick_line(float fx1, float fy1, float fx2, float fy2, RGB_COLOUR col, float thickness)
{
	VERTEX vertices[4];
	VERTEX *polygon;
	VECTOR normal;
	float nx;
	float ny;
	RGB_COLOUR specular;
	unsigned char or_code;
	unsigned char and_code;

	if (!d3d_scene_begun)
		return;
	specular.r = 0;
	specular.g = 0;
	specular.b = 0;
	specular.a = 255;
	normal.x = fy2 - fy1;
	normal.y = fx1 - fx2;
	normal.z = 0.0f;
	normal.w = 0.0f;
	vector_xyz_safe_normalise_function(&normal, &normal);
	nx = normal.x * thickness;
	ny = normal.y * thickness;
	vertices[0].i = fx1 - nx;
	vertices[0].j = fy1 - ny;
	vertices[1].i = fx1 + nx;
	vertices[1].j = fy1 + ny;
	vertices[2].i = fx2 - nx;
	vertices[2].j = fy2 - ny;
	vertices[3].i = fx2 + nx;
	vertices[3].j = fy2 + ny;
	vertices[0].outcode = generate_2d_outcode(vertices[0].i, vertices[0].j);
	vertices[1].outcode = generate_2d_outcode(vertices[1].i, vertices[1].j);
	vertices[2].outcode = generate_2d_outcode(vertices[2].i, vertices[2].j);
	vertices[3].outcode = generate_2d_outcode(vertices[3].i, vertices[3].j);
	vertices[0].next_vertex = &vertices[1];
	vertices[1].next_vertex = &vertices[3];
	vertices[3].next_vertex = &vertices[2];
	vertices[2].next_vertex = NULL;
	vertices[0].z = 10.0f;
	vertices[0].q = 0.1f;
	vertices[1].z = 10.0f;
	vertices[1].q = 0.1f;
	vertices[2].z = 10.0f;
	vertices[2].q = 0.1f;
	vertices[3].z = 10.0f;
	vertices[3].q = 0.1f;
	and_code = or_code = vertices[0].outcode;
	or_code |= vertices[1].outcode;
	and_code &= vertices[1].outcode;
	or_code |= vertices[2].outcode;
	and_code &= vertices[2].outcode;
	or_code |= vertices[3].outcode;
	and_code &= vertices[3].outcode;
	if (!and_code)
	{
		polygon = vertices;
		if (or_code)
		{
			clip_3d_coord = 0;
			polygon = clip_3d_polygon(vertices, or_code);
		}
		if (polygon)
		{
			depth_add = depth_maximum;
			if (col.a != 255)
				set_d3d_alpha_fog_zbuffer(1, 0, 0, 0);
			else
				set_d3d_alpha_fog_zbuffer(0, 0, 0, 0);
			set_d3d_render_state(D3DRS_SPECULARENABLE, 0);
			set_d3d_texture_stage_state(0, 1, 1);
			draw_flat_polygon(polygon, *(unsigned long *)&col, *(unsigned long *)&specular);
			depth_add = depth_centre;
		}
	}
}

/* Each pixel twice: a line that is wider than high gets the pixel above as well, the others the one to the left. */
// FUNCTION: 0x419800
void draw_double_line(float x1, float y1, float x2, float y2, RGB_COLOUR col)
{
	int x;
	int y;
	int dx;
	int ix1;
	int iy1;
	int ix2;
	int iy2;
	int ady;
	int error;
	int pitch;
	unsigned char *bits;

	if (get_screen_bytes_per_pixel(active_screen) == 2)
	{
		int dy;
		unsigned short pixel = get_screen_pixel_from_colour(col);

		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		float_to_int(x1, &ix1);
		float_to_int(y1, &iy1);
		float_to_int(x2, &ix2);
		float_to_int(y2, &iy2);
		dx = ix2 - ix1;
		dy = iy2 - iy1;
		if (dx < 0)
		{
			dx = -dx;
			ady = dy;
			if (dy < 0)
			{
				ady = -ady;
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 >= ix2; ix1--)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned short, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1--;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 >= iy2; iy1--)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned short, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1--;
						}
					}
				}
			}
			else
			{
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 >= ix2; ix1--)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned short, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1++;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 <= iy2; iy1++)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned short, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1--;
						}
					}
				}
			}
		}
		else
		{
			ady = dy;
			if (dy < 0)
			{
				ady = -ady;
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 <= ix2; ix1++)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned short, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1--;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 >= iy2; iy1--)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned short, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1++;
						}
					}
				}
			}
			else
			{
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 <= ix2; ix1++)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned short, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1++;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 <= iy2; iy1++)
					{
						PUT_PIXEL(unsigned short, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned short, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1++;
						}
					}
				}
			}
		}
	}
	else
	{
		int dy;
		unsigned int pixel = get_screen_pixel_from_colour(col);

		bits = get_screen_data(active_screen);
		pitch = get_screen_pitch(active_screen);
		float_to_int(x1, &ix1);
		float_to_int(y1, &iy1);
		float_to_int(x2, &ix2);
		float_to_int(y2, &iy2);
		dx = ix2 - ix1;
		dy = iy2 - iy1;
		if (dx < 0)
		{
			dx = -dx;
			ady = dy;
			if (dy < 0)
			{
				ady = -ady;
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 >= ix2; ix1--)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned int, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1--;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 >= iy2; iy1--)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned int, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1--;
						}
					}
				}
			}
			else
			{
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 >= ix2; ix1--)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned int, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1++;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 <= iy2; iy1++)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned int, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1--;
						}
					}
				}
			}
		}
		else
		{
			ady = dy;
			if (dy < 0)
			{
				ady = -ady;
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 <= ix2; ix1++)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned int, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1--;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 >= iy2; iy1--)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned int, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1++;
						}
					}
				}
			}
			else
			{
				if (dx > ady)
				{
					error = (dx + 1) >> 1;
					for (; ix1 <= ix2; ix1++)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						y = iy1 - 1;
						if (y >= ui_pixel_viewport.y1)
							PUT_PIXEL(unsigned int, ix1, y);
						error -= ady;
						if (error <= 0)
						{
							iy1++;
							error += dx;
						}
					}
				}
				else
				{
					error = (ady + 1) >> 1;
					for (; iy1 <= iy2; iy1++)
					{
						PUT_PIXEL(unsigned int, ix1, iy1);
						x = ix1 - 1;
						if (x >= ui_pixel_viewport.x1)
							PUT_PIXEL(unsigned int, x, iy1);
						error -= dx;
						if (error <= 0)
						{
							error += ady;
							ix1++;
						}
					}
				}
			}
		}
	}
}

/* A point's z is the width of the line there, its w the opacity. */
// FUNCTION: 0x41a190
void draw_textured_thick_poly_line(int number_of_points, VECTOR *point_data, RGB_COLOUR col, struct TEXTURE *texture)
{
	VERTEX vertices[MAXIMUM_LINE_VERTICES];
	VERTEX *vertex;
	int loop;
	VECTOR tangent;
	VECTOR vec2;
	VECTOR normal;
	VECTOR last_point;
	float ny;
	VECTOR current_point;
	VECTOR vec1;
	VECTOR next_point;
	float radius;
	float alpha;

	if (!d3d_scene_begun)
		return;
	set_d3d_render_state_without_flush(D3DRS_ALPHABLENDENABLE, 1);
	set_d3d_render_state_without_flush(D3DRS_ZWRITEENABLE, 0);
	set_d3d_sampler_state_without_flush(0, 7, 0);
	set_d3d_sampler_state_without_flush(0, 6, 2);
	set_d3d_sampler_state_without_flush(0, 5, 2);
	set_d3d_texture(0, texture->d3d_texture);
	set_d3d_texture_stage_state_without_flush(0, 1, 4);
	set_d3d_texture_stage_state_without_flush(0, 2, 2);
	set_d3d_texture_stage_state_without_flush(0, 3, 0);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_texture_stage_state_without_flush(1, 1, 1);
	set_d3d_texture_stage_state_without_flush(1, 4, 1);
	set_d3d_render_state_without_flush(D3DRS_SRCBLEND, 5);
	set_d3d_render_state_without_flush(D3DRS_DESTBLEND, 6);
	vertex = vertices;
	for (loop = 0; loop < number_of_points; loop++)
	{
		radius = point_data[loop].z;
		radius *= 0.5f;
		alpha = point_data[loop].w * 255.0f;
		current_point.x = point_data[loop].x;
		current_point.y = point_data[loop].y;
		current_point.z = 0.0f;
		current_point.w = 0.0f;
		if (loop == 0)
		{
			VECTOR_COPY(next_point, point_data[1]);
			VECTOR_SUBTRACT(vec1, next_point, current_point);
			vec1.z = 0.0f;
			vec1.w = 0.0f;
			vector_xyz_safe_normalise_function(&tangent, &vec1);
		}
		else if (loop == number_of_points - 1)
		{
			VECTOR_COPY(last_point, point_data[loop - 1]);
			VECTOR_SUBTRACT(vec1, current_point, last_point);
			vec1.z = 0.0f;
			vec1.w = 0.0f;
			vector_xyz_safe_normalise_function(&tangent, &vec1);
		}
		else
		{
			VECTOR_COPY(next_point, point_data[loop + 1]);
			VECTOR_COPY(last_point, point_data[loop - 1]);
			VECTOR_SUBTRACT(vec1, current_point, last_point);
			vec1.z = 0.0f;
			vec1.w = 0.0f;
			VECTOR_SUBTRACT(vec2, next_point, current_point);
			vector_xyz_safe_normalise_function(&vec1, &vec1);
			vec2.z = 0.0f;
			vec2.w = 0.0f;
			vector_xyz_safe_normalise_function(&vec2, &vec2);
			VECTOR_ADD(tangent, vec1, vec2);
			vector_xyz_safe_normalise_function(&tangent, &tangent);
		}
		ny = -tangent.x;
		normal.x = tangent.y;
		normal.y = ny;
		normal.z = 0.0f;
		normal.w = 0.0f;
		VECTOR_ADD_SCALED(vec1, current_point, normal, -radius);
		VECTOR_ADD_SCALED(vec2, current_point, normal, radius);
		vertex->i = vec1.x;
		vertex->j = vec1.y;
		vertex->z = 10.0f;
		vertex->q = 0.1f;
		vertex->u = 0.0f;
		vertex->v = 0.0f;
		*(unsigned long *)&vertex->colour1 = D3DCOLOR_ARGB((unsigned char)alpha, col.r, col.g, col.b);
		vertex->next_vertex = vertex + 1;
		vertex++;
		vertex->i = vec2.x;
		vertex->j = vec2.y;
		vertex->z = 10.0f;
		vertex->q = 0.1f;
		vertex->u = 1.0f;
		vertex->v = 0.0f;
		*(unsigned long *)&vertex->colour1 = D3DCOLOR_ARGB((unsigned char)alpha, col.r, col.g, col.b);
		vertex->next_vertex = vertex + 1;
		vertex++;
	}
	vertex--;
	vertex->next_vertex = NULL;
	draw_vertex_list(vertices);
	set_d3d_render_state_without_flush(D3DRS_ZWRITEENABLE, 1);
}

/* 0 when nothing of the line is inside the viewport. The coordinates are compared as integers. */
// FUNCTION: 0x41a5c0
int clip_2d_line(float *x1, float *y1, float *x2, float *y2)
{
	int outcode1 = generate_2d_outcode(*x1, *y1);
	int outcode2 = generate_2d_outcode(*x2, *y2);

	if (outcode1 & outcode2)
		return 0;
	if (!(outcode1 | outcode2))
		return 1;
	if (*(int *)x1 < *(int *)&ui_viewport.x1)
		clip_2d_line_xmin(x1, y1, x2, y2);
	if (*(int *)x2 < *(int *)&ui_viewport.x1)
		clip_2d_line_xmin(x2, y2, x1, y1);
	if (*(int *)x1 > *(int *)&ui_viewport.x2)
		clip_2d_line_xmax(x1, y1, x2, y2);
	if (*(int *)x2 > *(int *)&ui_viewport.x2)
		clip_2d_line_xmax(x2, y2, x1, y1);
	if (*(int *)y1 < *(int *)&ui_viewport.y1)
		clip_2d_line_ymin(x1, y1, x2, y2);
	if (*(int *)y2 < *(int *)&ui_viewport.y1)
		clip_2d_line_ymin(x2, y2, x1, y1);
	if (*(int *)y1 > *(int *)&ui_viewport.y2)
		clip_2d_line_ymax(x1, y1, x2, y2);
	if (*(int *)y2 > *(int *)&ui_viewport.y2)
		clip_2d_line_ymax(x2, y2, x1, y1);
	outcode1 = generate_2d_outcode(*x1, *y1);
	outcode2 = generate_2d_outcode(*x2, *y2);
	if (outcode1 | outcode2)
		return 0;
	return 1;
}

// FUNCTION: 0x41a710
void clip_2d_line_xmin(float *x1, float *y1, float *x2, float *y2)
{
	float distance = ui_viewport.x1 - *x2;
	float t = distance / (*x2 - *x1);

	*x1 = ui_viewport.x1;
	*y1 = (*y2 - *y1) * t + *y2;
}

// FUNCTION: 0x41a740
void clip_2d_line_xmax(float *x1, float *y1, float *x2, float *y2)
{
	float distance = ui_viewport.x2 - *x2;
	float t = distance / (*x2 - *x1);

	*x1 = ui_viewport.x2;
	*y1 = (*y2 - *y1) * t + *y2;
}

// FUNCTION: 0x41a770
void clip_2d_line_ymin(float *x1, float *y1, float *x2, float *y2)
{
	float distance = ui_viewport.y1 - *y2;
	float t = distance / (*y2 - *y1);

	*x1 = (*x2 - *x1) * t + *x2;
	*y1 = ui_viewport.y1;
}

// FUNCTION: 0x41a7a0
void clip_2d_line_ymax(float *x1, float *y1, float *x2, float *y2)
{
	float distance = ui_viewport.y2 - *y2;
	float t = distance / (*y2 - *y1);

	*x1 = (*x2 - *x1) * t + *x2;
	*y1 = ui_viewport.y2;
}

// FUNCTION: 0x41a7d0
int generate_2d_outcode(float i, float j)
{
	float xmax = ui_viewport.x2 - i;
	float xmin = i - ui_viewport.x1;
	float ymax = ui_viewport.y2 - j;
	float ymin = j - ui_viewport.y1;
	unsigned int ixmin = *(unsigned int *)&xmin;
	unsigned int iymin = *(unsigned int *)&ymin;
	unsigned int ixmax = *(unsigned int *)&xmax;
	unsigned int iymax = *(unsigned int *)&ymax;

	ixmin >>= 31;
	iymin = (iymin & 0x80000000) >> 30;
	ixmin &= 1;
	ixmax >>= 29;
	iymax = (iymax & 0x80000000) >> 28;
	ixmax &= 4;
	ixmin |= iymin;
	ixmax |= iymax;
	return ixmin | ixmax;
}
