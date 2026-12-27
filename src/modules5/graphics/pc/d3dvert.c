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

extern void func_414f20(void);
extern void func_414f60(D3D_BUFFER_SLOT *slot);
extern void func_415090(D3D_BUFFER_SLOT *slot);
extern void func_415180(void);
extern void get_d3d_texture_key(D3D_SLOT_KEY *key);

void func_416bb0(void);
void func_416d60(void);
void func_416f10(void);

// FUNCTION: 0x416aa0
D3D_VERTEX *func_416aa0(D3D_DRAW_ITEM *list, int *count)
{
	int number;

	for (number = 0; list; number++)
		list = list->next;
	*count = number;
	if (!data_5b6660)
	{
		func_415180();
		func_416bb0();
	}
	while (data_5b6660->vertex_count + number >= D3D_SLOT_VERTICES)
	{
		func_414f60(data_5b6660);
		data_5b6660 = 0;
		func_416bb0();
	}
	return &data_5b6660->vertex_data[data_5b6660->vertex_count];
}

// FUNCTION: 0x416b00
D3D_VERTEX *func_416b00(D3D_DRAW_ITEM *list, int *count)
{
	int number;

	for (number = 0; list; number++)
		list = list->next;
	*count = number;
	if (!data_5b6664)
	{
		func_415180();
		func_416d60();
	}
	while (data_5b6664->vertex_count + number >= D3D_SLOT_VERTICES)
	{
		func_415090(data_5b6664);
		data_5b6664 = 0;
		func_416d60();
	}
	return &data_5b6664->vertex_data[data_5b6664->vertex_count];
}

// FUNCTION: 0x416b60
D3D_VERTEX *func_416b60(void)
{
	if (!data_5b6668)
	{
		func_414f20();
		func_416f10();
	}
	while (data_5b6668->vertex_count + 2 >= D3D_SLOT_VERTICES)
	{
		func_415180();
		func_416f10();
	}
	return &data_5b6668->vertex_data[data_5b6668->vertex_count];
}

/* source uncertain (docs/uncertain-matches.md): the null tests of the slot after it is found. */
// FUNCTION: 0x416bb0
void func_416bb0(void)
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
		if (data_5b37a0[i].vertex_data)
		{
			if (data_5b37a0[i].key.data_0 == key.data_0)
			{
				index = i;
				found = 1;
				break;
			}
			if (data_5b37a0[i].vertex_count > largest)
			{
				largest_index = i;
				largest = data_5b37a0[i].vertex_count;
			}
		}
		else if (candidate == -1)
			candidate = i;
		else if (data_5b37a0[i].priority > data_5b37a0[candidate].priority)
			candidate = i;
	}
	if (!found)
	{
		if (candidate != -1)
			index = candidate;
		else
		{
			func_414f60(&data_5b37a0[largest_index]);
			index = largest_index;
		}
	}
	data_5b6660 = &data_5b37a0[index];
	if (!data_5b6660->vertex_data)
	{
		if (data_5b6660)
			data_5b6660->vertex_count = 0;
		data_5b6660->index_count = 0;
		if (data_5b6660)
		{
			data_5b6660->key.data_0 = key.data_0;
			data_5b6660->key.data_4 = key.data_4;
		}
		data_5b6660->vertex_data = lock_d3d_vertex_buffer(data_5b6660->vertices, 0, 0x2f40, 0);
		if (data_5b6660)
		{
			if (IsBadHugeWritePtr(data_5b6660->vertex_data, 0x2f40))
			{
#line 221 "\modules5\graphics\pc\d3dvert.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("d3d returned an invalid pointer to vertices");
			}
		}
		data_5b6660->index_data = lock_d3d_index_buffer(data_5b6660->indices, 0, 0x1000, 0);
		if (IsBadHugeWritePtr(data_5b6660->index_data, 0x1000))
		{
#line 230 "\modules5\graphics\pc\d3dvert.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("d3d returned an invalid pointer to indices");
		}
	}
}

/* source uncertain (docs/uncertain-matches.md): the null tests of the slot after it is found. */
// FUNCTION: 0x416d60
void func_416d60(void)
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
		if (data_5b4da0[i].vertex_data)
		{
			if (data_5b4da0[i].key.data_0 == key.data_0)
			{
				index = i;
				found = 1;
				break;
			}
			if (data_5b4da0[i].vertex_count > largest)
			{
				largest_index = i;
				largest = data_5b4da0[i].vertex_count;
			}
		}
		else if (candidate == -1)
			candidate = i;
		else if (data_5b4da0[i].priority > data_5b4da0[candidate].priority)
			candidate = i;
	}
	if (!found)
	{
		if (candidate != -1)
			index = candidate;
		else
		{
			func_415090(&data_5b4da0[largest_index]);
			index = largest_index;
		}
	}
	data_5b6664 = &data_5b4da0[index];
	if (!data_5b6664->vertex_data)
	{
		if (data_5b6664)
			data_5b6664->vertex_count = 0;
		data_5b6664->index_count = 0;
		if (data_5b6664)
		{
			data_5b6664->key.data_0 = key.data_0;
			data_5b6664->key.data_4 = key.data_4;
		}
		data_5b6664->vertex_data = lock_d3d_vertex_buffer(data_5b6664->vertices, 0, 0x2f40, 0);
		if (data_5b6664)
		{
			if (IsBadHugeWritePtr(data_5b6664->vertex_data, 0x2f40))
			{
#line 335 "\modules5\graphics\pc\d3dvert.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("d3d returned an invalid pointer to vertices");
			}
		}
		data_5b6664->index_data = lock_d3d_index_buffer(data_5b6664->indices, 0, 0x1000, 0);
		if (IsBadHugeWritePtr(data_5b6664->index_data, 0x1000))
		{
#line 344 "\modules5\graphics\pc\d3dvert.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("d3d returned an invalid pointer to indices");
		}
	}
}

// FUNCTION: 0x416f10
void func_416f10(void)
{
	int i;
	int index;
	int largest_index = 0;
	int largest = 0;
	int found = 0;

	for (i = 0; i < 16; i++)
	{
		if (!data_5b63a0[i].vertex_data)
		{
			index = i;
			found = 1;
			break;
		}
		if (data_5b63a0[i].vertex_count > largest)
		{
			largest_index = i;
			largest = data_5b63a0[i].vertex_count;
		}
	}
	if (!found)
	{
		data_5b6668 = &data_5b63a0[largest_index];
		index = largest_index;
		func_415180();
	}
	data_5b6668 = &data_5b63a0[index];
	if (!data_5b6668->vertex_data)
	{
		data_5b6668->vertex_count = 0;
		data_5b6668->index_count = 0;
		data_5b6668->index_data = lock_d3d_index_buffer(data_5b6668->indices, 0, 0x1000, 0);
		data_5b6668->vertex_data = lock_d3d_vertex_buffer(data_5b6668->vertices, 0, 0x2f40, 0);
	}
}
