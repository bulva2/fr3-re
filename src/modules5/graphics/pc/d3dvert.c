/* \modules5\graphics\pc\d3dvert.c: handing out space in the dynamic vertex and index buffer slots. Names are ours. */

#include <badptr.h>
#include <debug.h>
#include <d3dvert.h>
#include <d3dwrap.h>

/* Whatever is drawn: only the link is known. */
typedef struct D3D_DRAW_ITEM
{
	char pad_0[0x28];
	struct D3D_DRAW_ITEM *next;
} D3D_DRAW_ITEM;

extern void flush_current_triangle_slot(void);
extern void flush_triangle_slot(D3D_BUFFER_SLOT *slot);
extern void flush_point_slot(D3D_BUFFER_SLOT *slot);
extern void flush_current_line_slot(void);
extern void get_d3d_texture_key(D3D_SLOT_KEY *key);

void find_triangle_slot(void);
void find_point_slot(void);
void find_line_slot(void);

// FUNCTION: 0x416aa0
D3D_VERTEX *allocate_triangle_vertices(D3D_DRAW_ITEM *list, int *count)
{
	int number;

	for (number = 0; list; number++)
		list = list->next;
	*count = number;
	if (!triangle_slot)
	{
		flush_current_line_slot();
		find_triangle_slot();
	}
	while (triangle_slot->vertex_count + number >= D3D_SLOT_VERTICES)
	{
		flush_triangle_slot(triangle_slot);
		triangle_slot = 0;
		find_triangle_slot();
	}
	return &triangle_slot->vertex_data[triangle_slot->vertex_count];
}

// FUNCTION: 0x416b00
D3D_VERTEX *allocate_point_vertices(D3D_DRAW_ITEM *list, int *count)
{
	int number;

	for (number = 0; list; number++)
		list = list->next;
	*count = number;
	if (!point_slot)
	{
		flush_current_line_slot();
		find_point_slot();
	}
	while (point_slot->vertex_count + number >= D3D_SLOT_VERTICES)
	{
		flush_point_slot(point_slot);
		point_slot = 0;
		find_point_slot();
	}
	return &point_slot->vertex_data[point_slot->vertex_count];
}

// FUNCTION: 0x416b60
D3D_VERTEX *allocate_line_vertices(void)
{
	if (!line_slot)
	{
		flush_current_triangle_slot();
		find_line_slot();
	}
	while (line_slot->vertex_count + 2 >= D3D_SLOT_VERTICES)
	{
		flush_current_line_slot();
		find_line_slot();
	}
	return &line_slot->vertex_data[line_slot->vertex_count];
}

/* source uncertain (docs/uncertain-matches.md): the null tests of the slot after it is found. */
// FUNCTION: 0x416bb0
void find_triangle_slot(void)
{
	D3D_SLOT_KEY key;
	int index = -1;
	int candidate = -1;
	int i;
	int largest_index = 0;
	int found = 0;
	int largest = 0;

	get_d3d_texture_key(&key);
	for (i = 0; i < 128; i++)
	{
		if (triangle_slots[i].vertex_data)
		{
			if (triangle_slots[i].key.data_0 == key.data_0)
			{
				index = i;
				found = 1;
				break;
			}
			if (triangle_slots[i].vertex_count > largest)
			{
				largest_index = i;
				largest = triangle_slots[i].vertex_count;
			}
		}
		else if (candidate == -1)
			candidate = i;
		else if (triangle_slots[i].priority > triangle_slots[candidate].priority)
			candidate = i;
	}
	if (!found)
	{
		if (candidate != -1)
			index = candidate;
		else
		{
			flush_triangle_slot(&triangle_slots[largest_index]);
			index = largest_index;
		}
	}
	triangle_slot = &triangle_slots[index];
	if (!triangle_slot->vertex_data)
	{
		if (triangle_slot)
			triangle_slot->vertex_count = 0;
		triangle_slot->index_count = 0;
		if (triangle_slot)
		{
			triangle_slot->key.data_0 = key.data_0;
			triangle_slot->key.data_4 = key.data_4;
		}
		triangle_slot->vertex_data = lock_d3d_vertex_buffer(triangle_slot->vertices, 0, 0x2f40, 0);
		if (triangle_slot)
		{
			if (IsBadHugeWritePtr(triangle_slot->vertex_data, 0x2f40))
			{
#line 221 "\modules5\graphics\pc\d3dvert.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("d3d returned an invalid pointer to vertices");
			}
		}
		triangle_slot->index_data = lock_d3d_index_buffer(triangle_slot->indices, 0, 0x1000, 0);
		if (IsBadHugeWritePtr(triangle_slot->index_data, 0x1000))
		{
#line 230 "\modules5\graphics\pc\d3dvert.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("d3d returned an invalid pointer to indices");
		}
	}
}

/* source uncertain (docs/uncertain-matches.md): the null tests of the slot after it is found. */
// FUNCTION: 0x416d60
void find_point_slot(void)
{
	D3D_SLOT_KEY key;
	int index = -1;
	int candidate = -1;
	int i;
	int largest_index = 0;
	int found = 0;
	int largest = 0;

	get_d3d_texture_key(&key);
	for (i = 0; i < 128; i++)
	{
		if (point_slots[i].vertex_data)
		{
			if (point_slots[i].key.data_0 == key.data_0)
			{
				index = i;
				found = 1;
				break;
			}
			if (point_slots[i].vertex_count > largest)
			{
				largest_index = i;
				largest = point_slots[i].vertex_count;
			}
		}
		else if (candidate == -1)
			candidate = i;
		else if (point_slots[i].priority > point_slots[candidate].priority)
			candidate = i;
	}
	if (!found)
	{
		if (candidate != -1)
			index = candidate;
		else
		{
			flush_point_slot(&point_slots[largest_index]);
			index = largest_index;
		}
	}
	point_slot = &point_slots[index];
	if (!point_slot->vertex_data)
	{
		if (point_slot)
			point_slot->vertex_count = 0;
		point_slot->index_count = 0;
		if (point_slot)
		{
			point_slot->key.data_0 = key.data_0;
			point_slot->key.data_4 = key.data_4;
		}
		point_slot->vertex_data = lock_d3d_vertex_buffer(point_slot->vertices, 0, 0x2f40, 0);
		if (point_slot)
		{
			if (IsBadHugeWritePtr(point_slot->vertex_data, 0x2f40))
			{
#line 335 "\modules5\graphics\pc\d3dvert.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("d3d returned an invalid pointer to vertices");
			}
		}
		point_slot->index_data = lock_d3d_index_buffer(point_slot->indices, 0, 0x1000, 0);
		if (IsBadHugeWritePtr(point_slot->index_data, 0x1000))
		{
#line 344 "\modules5\graphics\pc\d3dvert.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("d3d returned an invalid pointer to indices");
		}
	}
}

// FUNCTION: 0x416f10
void find_line_slot(void)
{
	int i;
	int index;
	int largest_index = 0;
	int largest = 0;
	int found = 0;

	for (i = 0; i < 16; i++)
	{
		if (!line_slots[i].vertex_data)
		{
			index = i;
			found = 1;
			break;
		}
		if (line_slots[i].vertex_count > largest)
		{
			largest_index = i;
			largest = line_slots[i].vertex_count;
		}
	}
	if (!found)
	{
		line_slot = &line_slots[largest_index];
		index = largest_index;
		flush_current_line_slot();
	}
	line_slot = &line_slots[index];
	if (!line_slot->vertex_data)
	{
		line_slot->vertex_count = 0;
		line_slot->index_count = 0;
		line_slot->index_data = lock_d3d_index_buffer(line_slot->indices, 0, 0x1000, 0);
		line_slot->vertex_data = lock_d3d_vertex_buffer(line_slot->vertices, 0, 0x2f40, 0);
	}
}
