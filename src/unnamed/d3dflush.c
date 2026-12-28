/* d3dflush.c (our name): drawing and emptying the dynamic vertex and index buffer slots: triangles (triangle_slots), points
   (point_slots) and lines (line_slots). Names are ours. Original range 0x414e90-0x4154a1. */

#include <d3dvert.h>
#include <pshader.h>
#include <d3dwrap.h>
#include <d3dinfo.h>

#define D3D_VERTEX_FORMAT 0x1c4			/* XYZRHW, diffuse, specular, one texture coordinate pair */
#define D3DRS_CLIPPING 0x88
#define D3DRS_LIGHTING 0x89

extern int d3d_number_of_triangle_draws;
extern int d3d_number_of_point_draws;
extern int d3d_number_of_line_draws;
extern int d3d_lines_drawn_last;

extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state_without_flush(int state, int value);
extern void triangle_indices_added_stub(void);
extern void point_indices_added_stub(void);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);

int d3d_buffer_slots_held;

void flush_current_triangle_slot(void);
void flush_triangle_slot(D3D_BUFFER_SLOT *slot);
void flush_current_point_slot(void);
void flush_point_slot(D3D_BUFFER_SLOT *slot);
void flush_current_line_slot(void);
void flush_line_slot(D3D_BUFFER_SLOT *slot);
void age_d3d_buffer_slots(void);
void flush_all_d3d_buffer_slots(void);
void d3dflush_stub_4154a0(void);

// FUNCTION: 0x414e90
void set_d3d_buffer_slots_held(int a)
{
	if (a)
		d3d_buffer_slots_held = 346;
	else
	{
		flush_all_d3d_buffer_slots();
		d3d_buffer_slots_held = 0;
	}
}

// FUNCTION: 0x414eb0
void reset_d3d_buffer_slots(void)
{
	int i;

	set_d3d_buffer_slots_held(0);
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
void flush_current_triangle_slot(void)
{
	if (triangle_slot && triangle_slot->vertex_count)
	{
		flush_triangle_slot(triangle_slot);
		triangle_slot = 0;
	}
	else
		triangle_slot = 0;
}

// FUNCTION: 0x414f60
void flush_triangle_slot(D3D_BUFFER_SLOT *slot)
{
	if (slot->vertex_count)
	{
		d3dflush_stub_4154a0();
		unlock_d3d_index_buffer(slot->indices);
		unlock_d3d_vertex_buffer(slot->vertices);
		set_d3d_render_state_without_flush(D3DRS_CLIPPING, 1);
		set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
		if (d3d.mixed_vertex_processing)
			set_d3d_software_vertex_processing(0);
		set_d3d_indices(slot->indices, 0);
		set_d3d_pipeline_type(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_triangle_list(0, slot->vertex_count, 0, slot->index_count);
		d3d_number_of_triangle_draws++;
		age_d3d_buffer_slots();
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
void flush_current_point_slot(void)
{
	if (point_slot && point_slot->vertex_count)
	{
		flush_point_slot(point_slot);
		point_slot = 0;
	}
	else
		point_slot = 0;
}

// FUNCTION: 0x415090
void flush_point_slot(D3D_BUFFER_SLOT *slot)
{
	if (slot->vertex_count)
	{
		d3dflush_stub_4154a0();
		unlock_d3d_index_buffer(slot->indices);
		unlock_d3d_vertex_buffer(slot->vertices);
		set_d3d_render_state_without_flush(D3DRS_CLIPPING, 1);
		set_d3d_render_state_without_flush(D3DRS_LIGHTING, 0);
		if (d3d.mixed_vertex_processing)
			set_d3d_software_vertex_processing(0);
		set_d3d_indices(slot->indices, 0);
		set_d3d_pipeline_type(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_triangle_strip(0, slot->vertex_count, 0, slot->index_count);
		d3d_number_of_point_draws++;
		age_d3d_buffer_slots();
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
void flush_current_line_slot(void)
{
	if (line_slot && line_slot->vertex_count)
	{
		if (d3d_lines_drawn_last)
		{
			flush_current_triangle_slot();
			flush_current_point_slot();
		}
		flush_line_slot(line_slot);
		line_slot = 0;
	}
}

// FUNCTION: 0x4151c0
void flush_line_slot(D3D_BUFFER_SLOT *slot)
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
		set_d3d_pipeline_type(1);
		set_d3d_vertex_format(D3D_VERTEX_FORMAT);
		set_vertex_shader(-1);
		set_pixel_shader(-1);
		set_d3d_stream(0, slot->vertices, sizeof(D3D_VERTEX));
		draw_d3d_line_list(0, slot->vertex_count, 0, slot->index_count);
		d3d_number_of_line_draws++;
		age_d3d_buffer_slots();
	}
	slot->vertex_data = 0;
	slot->index_data = 0;
	slot->priority = 0;
}

// FUNCTION: 0x415290
void age_d3d_buffer_slots(void)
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
void flush_all_d3d_buffer_slots(void)
{
	int i;

	for (i = 0; i < 128; i++)
	{
		if (triangle_slots[i].vertex_data)
			flush_triangle_slot(&triangle_slots[i]);
	}
	triangle_slot = 0;
	for (i = 0; i < 16; i++)
	{
		if (line_slots[i].vertex_data)
			flush_line_slot(&line_slots[i]);
	}
	line_slot = 0;
}

// FUNCTION: 0x415350
void add_triangle_fan_indices(int number_of_vertices, int unused)			/* the indices of a triangle fan */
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
	triangle_indices_added_stub();
	flush_current_line_slot();
}

// FUNCTION: 0x4153f0
void add_point_indices(int number_of_vertices, int unused)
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
	point_indices_added_stub();
	flush_current_line_slot();
}

// FUNCTION: 0x415450
void add_line_indices(void)
{
	unsigned short *index_data = line_slot->index_data;
	int index = line_slot->index_count;
	int vertex = line_slot->vertex_count;

	index_data[index++] = vertex++;
	index_data[index++] = vertex++;
	line_slot->vertex_count = vertex;
	line_slot->index_count = index;
	flush_current_triangle_slot();
	flush_current_point_slot();
}

// FUNCTION: 0x4154a0
void d3dflush_stub_4154a0(void)
{
}
