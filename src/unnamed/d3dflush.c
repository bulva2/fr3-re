/* d3dflush.c (our name): drawing and emptying the dynamic vertex and index buffer slots: triangles (data_5b37a0), points
   (data_5b4da0) and lines (data_5b63a0). Names are ours. Original range 0x414e90-0x4154a1. */

#include <d3dvert.h>
#include <pshader.h>
#include <d3dwrap.h>

#define D3D_VERTEX_FORMAT 0x1c4			/* XYZRHW, diffuse, specular, one texture coordinate pair */
#define D3DRS_CLIPPING 0x88
#define D3DRS_LIGHTING 0x89

extern int data_5b371c;
extern int data_5b6700;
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
		data_5b37a0[i].vertex_data = 0;
		data_5b37a0[i].key.data_0 = 0;
		data_5b37a0[i].key.data_4 = 0;
		data_5b37a0[i].vertex_count = 0;
		data_5b37a0[i].index_count = 0;
	}
	for (i = 0; i < 16; i++)
	{
		data_5b63a0[i].vertex_data = 0;
		data_5b63a0[i].key.data_0 = 0;
		data_5b63a0[i].key.data_4 = 0;
		data_5b63a0[i].vertex_count = 0;
		data_5b63a0[i].index_count = 0;
	}
	data_5b6660 = 0;
	data_5b6668 = 0;
}

// FUNCTION: 0x414f20
void func_414f20(void)
{
	if (data_5b6660 && data_5b6660->vertex_count)
	{
		func_414f60(data_5b6660);
		data_5b6660 = 0;
	}
	else
		data_5b6660 = 0;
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
		if (data_5b371c)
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
	if (data_5b6664 && data_5b6664->vertex_count)
	{
		func_415090(data_5b6664);
		data_5b6664 = 0;
	}
	else
		data_5b6664 = 0;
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
		if (data_5b371c)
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
	if (data_5b6668 && data_5b6668->vertex_count)
	{
		if (data_58c994)
		{
			func_414f20();
			func_415050();
		}
		func_4151c0(data_5b6668);
		data_5b6668 = 0;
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
		if (data_5b371c)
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
		data_5b37a0[i].priority++;
	for (i = 0; i < 128; i++)
		data_5b4da0[i].priority++;
	for (i = 0; i < 16; i++)
		data_5b63a0[i].priority++;
}

// FUNCTION: 0x4152f0
void func_4152f0(void)
{
	int i;

	for (i = 0; i < 128; i++)
	{
		if (data_5b37a0[i].vertex_data)
			func_414f60(&data_5b37a0[i]);
	}
	data_5b6660 = 0;
	for (i = 0; i < 16; i++)
	{
		if (data_5b63a0[i].vertex_data)
			func_4151c0(&data_5b63a0[i]);
	}
	data_5b6668 = 0;
}

// FUNCTION: 0x415350
void func_415350(int number_of_vertices, int unused)			/* the indices of a triangle fan */
{
	unsigned short *index_data = data_5b6660->index_data;
	int first_vertex;
	int index = data_5b6660->index_count;
	int i;

	first_vertex = data_5b6660->vertex_count;
	for (i = 1; i < number_of_vertices - 1; i++)
	{
		index_data[index++] = first_vertex;
		index_data[index++] = first_vertex + i;
		index_data[index++] = first_vertex + i + 1;
	}
	data_5b6660->vertex_count += number_of_vertices;
	data_5b6660->index_count = index;
	func_416960();
	func_415180();
}

// FUNCTION: 0x4153f0
void func_4153f0(int number_of_vertices, int unused)
{
	unsigned short *index_data = data_5b6664->index_data;
	int index = data_5b6664->index_count;
	int first_vertex = data_5b6664->vertex_count;
	int i;

	for (i = 0; i < number_of_vertices; i++)
	{
		index_data[index] = first_vertex + i;
		index++;
	}
	data_5b6664->index_count = index;
	data_5b6664->vertex_count += number_of_vertices;
	func_416970();
	func_415180();
}

// FUNCTION: 0x415450
void func_415450(void)
{
	unsigned short *index_data = data_5b6668->index_data;
	int index = data_5b6668->index_count;
	int vertex = data_5b6668->vertex_count;

	index_data[index++] = vertex++;
	index_data[index++] = vertex++;
	data_5b6668->vertex_count = vertex;
	data_5b6668->index_count = index;
	func_414f20();
	func_415050();
}

// FUNCTION: 0x4154a0
void func_4154a0(void)
{
}
