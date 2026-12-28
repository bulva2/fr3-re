/* d3dflush.c (our name): drawing and emptying the dynamic vertex and index buffer slots: triangles (triangle_slots), points
   (point_slots) and lines (line_slots). Names are ours. Original range 0x414e90-0x4154a1. */

#include <d3dvert.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <d3dinfo.h>

#define D3D_VERTEX_FORMAT 0x1c4			/* XYZRHW, diffuse, specular, one texture coordinate pair */
#define D3DRS_CLIPPING 0x88
#define D3DRS_LIGHTING 0x89

extern int data_58c978;
extern int data_58c97c;
extern int data_58c980;
extern int data_58c994;

extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void func_416960(void);
extern void func_416970(void);
extern void func_416a90(int a);
extern void set_vertex_shader(int a);

int data_5b6700;

void func_414f20(void);
void func_414f60(D3D_BUFFER_SLOT *slot);
void func_415050(void);
void func_415090(D3D_BUFFER_SLOT *slot);
void func_415180(void);
void func_4151c0(D3D_BUFFER_SLOT *slot);
void func_415290(void);
void func_4152f0(void);
void func_4154a0(void);

// FUNCTION: 0x414e90
void func_414e90(int a)
{
	if (a)
		data_5b6700 = 346;
	else
	{
		func_4152f0();
		data_5b6700 = 0;
	}
}

// FUNCTION: 0x414eb0
void func_414eb0(void)
{
	int i;

	func_414e90(0);
	for (i = 0; i < 128; i++)
	{
		triangle_slots[i].vertex_data = 0;
		triangle_slots[i].key.data_0 = 0;
		triangle_slots[i].key.data_4 = 0;
		triangle_slots[i].vertex_count = 0;
		triangle_slots[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		line_slots[i].vertex_data = 0;
		line_slots[i].key.data_0 = 0;
		line_slots[i].key.data_4 = 0;
		line_slots[i].vertex_count = 0;
		line_slots[i].index_count = 0;
	}
	triangle_slot = 0;
	line_slot = 0;
}

// FUNCTION: 0x414f20
void func_414f20(void)
{
	if (triangle_slot && triangle_slot->vertex_count)
	{
		func_414f60(triangle_slot);
		triangle_slot = 0;
	}
	else
		triangle_slot = 0;
}

// FUNCTION: 0x414f60
void func_414f60(D3D_BUFFER_SLOT *slot)
{
	if (slot->vertex_count)
	{
		func_4154a0();
		unlock_d3d_index_buffer(slot->indices);
		unlock_d3d_vertex_buffer(slot->vertices);
		set_d3d_render_state_without_flush(D3DRS_CLIPPING, 1);
		set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
		if (d3d.mixed_vertex_processing)
			set_d3d_software_vertex_processing(0);
		set_d3d_indices(slot->indices, 0);
		func_416a90(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_triangle_list(0, slot->vertex_count, 0, slot->index_count);
		data_58c978++;
		func_415290();
	}
	slot->vertex_data = 0;
	slot->index_data = 0;
	slot->key.data_0 = 0;
	slot->key.data_4 = 0;
	slot->vertex_count = 0;
	slot->index_count = 0;
	slot->priority = 0;
}

// FUNCTION: 0x415050
void func_415050(void)
{
	if (point_slot && point_slot->vertex_count)
	{
		func_415090(point_slot);
		point_slot = 0;
	}
	else
		point_slot = 0;
}

// FUNCTION: 0x415090
void func_415090(D3D_BUFFER_SLOT *slot)
{
	if (slot->vertex_count)
	{
		func_4154a0();
		unlock_d3d_index_buffer(slot->indices);
		unlock_d3d_vertex_buffer(slot->vertices);
		set_d3d_render_state_without_flush(D3DRS_CLIPPING, 1);
		set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
		if (d3d.mixed_vertex_processing)
			set_d3d_software_vertex_processing(0);
		set_d3d_indices(slot->indices, 0);
		func_416a90(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_triangle_strip(0, slot->vertex_count, 0, slot->index_count);
		data_58c97c++;
		func_415290();
	}
	slot->vertex_data = 0;
	slot->index_data = 0;
	slot->key.data_0 = 0;
	slot->key.data_4 = 0;
	slot->vertex_count = 0;
	slot->index_count = 0;
	slot->priority = 0;
}

// FUNCTION: 0x415180
void func_415180(void)
{
	if (line_slot && line_slot->vertex_count)
	{
		if (data_58c994)
		{
			func_414f20();
			func_415050();
		}
		func_4151c0(line_slot);
		line_slot = 0;
	}
}

// FUNCTION: 0x4151c0
void func_4151c0(D3D_BUFFER_SLOT *slot)
{
	if (slot->vertex_count)
	{
		unlock_d3d_index_buffer(slot->indices);
		unlock_d3d_vertex_buffer(slot->vertices);
		set_d3d_render_state_without_flush(D3DRS_CLIPPING, 1);
		set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
		if (d3d.mixed_vertex_processing)
			set_d3d_software_vertex_processing(0);
		set_d3d_indices(slot->indices, 0);
		func_416a90(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_line_list(0, slot->vertex_count, 0, slot->index_count);
		data_58c980++;
		func_415290();
	}
	slot->vertex_data = 0;
	slot->index_data = 0;
	slot->priority = 0;
}

// FUNCTION: 0x415290
void func_415290(void)
{
	int i;

	for (i = 0; i < 128; i++)
		triangle_slots[i].priority++;
	for (i = 0; i < 128; i++)
		point_slots[i].priority++;
	for (i = 0; i < 16; i++)
		line_slots[i].priority++;
}

// FUNCTION: 0x4152f0
void func_4152f0(void)
{
	int i;

	for (i = 0; i < 128; i++)
	{
		if (triangle_slots[i].vertex_data)
			func_414f60(&triangle_slots[i]);
	}
	triangle_slot = 0;
	for (i = 0; i < 16; i++)
	{
		if (line_slots[i].vertex_data)
			func_4151c0(&line_slots[i]);
	}
	line_slot = 0;
}

// FUNCTION: 0x415350
void func_415350(int number_of_vertices, int unused)			/* the indices of a triangle fan */
{
	unsigned short *index_data = triangle_slot->index_data;
	int first_vertex;
	int index = triangle_slot->index_count;
	int i;

	first_vertex = triangle_slot->vertex_count;
	for (i = 1; i < number_of_vertices - 1; i++)
	{
		index_data[index++] = first_vertex;
		index_data[index++] = first_vertex + i;
		index_data[index++] = first_vertex + i + 1;
	}
	triangle_slot->vertex_count += number_of_vertices;
	triangle_slot->index_count = index;
	func_416960();
	func_415180();
}

// FUNCTION: 0x4153f0
void func_4153f0(int number_of_vertices, int unused)
{
	unsigned short *index_data = point_slot->index_data;
	int index = point_slot->index_count;
	int first_vertex = point_slot->vertex_count;
	int i;

	for (i = 0; i < number_of_vertices; i++)
	{
		index_data[index] = first_vertex + i;
		index++;
	}
	point_slot->index_count = index;
	point_slot->vertex_count += number_of_vertices;
	func_416970();
	func_415180();
}

// FUNCTION: 0x415450
void func_415450(void)
{
	unsigned short *index_data = line_slot->index_data;
	int index = line_slot->index_count;
	int vertex = line_slot->vertex_count;

	index_data[index++] = vertex++;
	index_data[index++] = vertex++;
	line_slot->vertex_count = vertex;
	line_slot->index_count = index;
	func_414f20();
	func_415050();
}

// FUNCTION: 0x4154a0
void func_4154a0(void)
{
}
