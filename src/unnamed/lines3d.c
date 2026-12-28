/* Lines in the 3D scene, for debugging (our file and function names): collected during the frame, drawn together at its end.
   Original range 0x44dde0-0x44e0a5. */

#include <stddef.h>
#include <string.h>
#include <3dview.h>
#include <d3dvert.h>
#include <lines3d.h>
#include <pshader.h>
#include <matrix.h>
#include <d3dwrap.h>
#include <d3dinfo.h>

#define MAXIMUM_3D_LINES 4096
#define NUMBER_OF_LINE_BUFFERS 8
#define LINE_VERTEX_FORMAT 0x42				/* D3DFVF_XYZ | D3DFVF_DIFFUSE */
#define D3DPT_LINELIST 2

typedef struct
{
	float x;
	float y;
	float z;
	float colour;						/* an RGB_COLOUR, copied as a float */
} LINE_VERTEX;

typedef struct
{
	LINE_VERTEX start;
	LINE_VERTEX end;
} LINE_3D;

/* Direct3D 9's device; only the slot used here */
typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods[83];
	long (__stdcall *DrawPrimitiveUP)(D3D_DEVICE *device, int primitive_type, unsigned int number_of_primitives, void *vertices,
		unsigned int vertex_size);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);

D3D_BUFFER *line_vertex_buffers[NUMBER_OF_LINE_BUFFERS];
LINE_3D list_3d_lines[MAXIMUM_3D_LINES];
int line_buffer_index;
int number_of_3d_lines;

// FUNCTION: 0x44dde0
void initialise_3d_lines(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_LINE_BUFFERS; i++)
		line_vertex_buffers[i] = create_d3d_vertex_buffer(sizeof(list_3d_lines), 8, LINE_VERTEX_FORMAT, 1);
	line_buffer_index = 0;
}

// FUNCTION: 0x44de20
void deinitialise_3d_lines(void)
{
	int i;

	for (i = 0; i < NUMBER_OF_LINE_BUFFERS; i++)
	{
		if (line_vertex_buffers[i])
		{
			release_d3d_vertex_buffer(line_vertex_buffers[i]);
			line_vertex_buffers[i] = NULL;
		}
	}
}

// FUNCTION: 0x44de60
void reset_3d_lines(void)
{
	number_of_3d_lines = 0;
}

// FUNCTION: 0x44de70
int add_3d_line_between_points(VECTOR *start, VECTOR *end, RGB_COLOUR colour)
{
	return add_3d_line(colour, start, end);
}

// FUNCTION: 0x44de80
int add_3d_line(RGB_COLOUR colour, VECTOR *start, VECTOR *end)
{
	LINE_3D *line;

	if (number_of_3d_lines + 1 > MAXIMUM_3D_LINES)
		return 0;
	line = &list_3d_lines[number_of_3d_lines];
	number_of_3d_lines++;
	line->start.x = start->x;
	line->start.y = start->y;
	line->start.z = start->z;
	line->start.colour = *(float *)&colour;
	line->end.x = end->x;
	line->end.y = end->y;
	line->end.z = end->z;
	line->end.colour = *(float *)&colour;
	return 1;
}

// FUNCTION: 0x44def0
void render_3d_lines(void)
{
	void *data;
	VIEWPOINT vp;

	if (!number_of_3d_lines)
		return;
	data = lock_d3d_vertex_buffer(line_vertex_buffers[line_buffer_index], 0, sizeof(list_3d_lines), 0);
	memcpy(data, list_3d_lines, number_of_3d_lines * sizeof(LINE_3D));
	unlock_d3d_vertex_buffer(line_vertex_buffers[line_buffer_index]);
	set_4d_identity_matrix(&vp);
	vp.position.x = -visual_3d_vp->position.x;
	vp.position.y = -visual_3d_vp->position.y;
	vp.position.z = -visual_3d_vp->position.z;
	vp.position.w = 1.0f;
	set_d3d_world_matrix(&vp);
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(LINE_VERTEX_FORMAT);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_texture_stage_state_without_flush(0, 1, 1);
	set_d3d_texture_stage_state_without_flush(0, 4, 1);
	set_d3d_render_state_without_flush(0x91, 2);
	set_d3d_render_state_without_flush(0x93, 2);
	set_d3d_render_state_without_flush(0x92, 2);
	set_d3d_render_state_without_flush(0x94, 1);
	set_d3d_render_state_without_flush(0x89, 0);
	set_d3d_render_state_without_flush(0x88, 1);
	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_indices(NULL, 0);
	set_d3d_stream(0, line_vertex_buffers[line_buffer_index], 0);
	d3d.device->lpVtbl->DrawPrimitiveUP(d3d.device, D3DPT_LINELIST, number_of_3d_lines, list_3d_lines, sizeof(LINE_VERTEX));
	line_buffer_index++;
	while (line_buffer_index >= NUMBER_OF_LINE_BUFFERS)
		line_buffer_index -= NUMBER_OF_LINE_BUFFERS;
}
