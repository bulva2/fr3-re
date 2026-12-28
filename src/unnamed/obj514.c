/* Object 514 (original file name unknown): bubble sort and element comparators for triggers and race standings. */

#include <string.h>
#include <flag582ab0.h>

typedef struct
{
	char pad0[0x28];
	float field_28;
} DATA_28;

typedef struct
{
	char pad0[0x28];
	int field_28;
	char pad28[0x64 - 0x2c];
	float field_64;
	char pad1[0x1d8 - 0x68];
	unsigned char field_1d8;
	char pad2[0x1f4 - 0x1d9];
	int field_1f4;
} ENTITY_DATA;

typedef struct
{
	char pad0[0x68];
	float field_68;
} DATA_68;

typedef struct ENTITY_514
{
	int type;
	ENTITY_DATA *data;
} ENTITY_514;

typedef struct
{
	char pad0[0x28];
	int field_28;
} DATA_514;

typedef struct
{
	char pad0[8];
	float field_8;
} ELEM_8;

typedef ENTITY_514 *(*GET_DATA_FN)(ENTITY_514 *en, int list_type);
extern GET_DATA_FN fn_get_entity_parent[][26];

// FUNCTION: 0x4f9b70
void bubble_sort(void *data, int count, int size, char (*compare)(void *, void *))
{
	char temp[0x80];
	int max_offset;
	int offset;
	int i;
	char *base;
	char swapped;

	if (count <= 1)
		return;
	base = data;
	max_offset = (count - 1) * size;
	for (i = 0; i < count - 1; i++)
	{
		swapped = 0;
		for (offset = size; offset <= max_offset; offset += size)
		{
			if (compare(&base[offset], &base[offset - size]))
			{
				memcpy(temp, &base[offset], size);
				memcpy(&base[offset], &base[offset - size], size);
				memcpy(&base[offset - size], temp, size);
				swapped = 1;
			}
		}
		if (!swapped)
			break;
	}
}

// FUNCTION: 0x4f9c50
int compare_int_values(int *a, int *b)
{
	return *a > *b;
}

// FUNCTION: 0x4f9c70
int compare_car_interpolants(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;
	DATA_68 *da = (DATA_68 *)ea->data;
	DATA_68 *db = (DATA_68 *)eb->data;

	return da->field_68 > db->field_68;
}

// FUNCTION: 0x4f9c90
int compare_car_race_positions(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *eb = *b;
	ENTITY_514 *ea = *a;
	unsigned char result;

	if (ea->data->field_1f4 > eb->data->field_1f4)
		result = 1;
	else if ((ea->data->field_1f4 == 1 && eb->data->field_1f4 == 1) || (ea->data->field_1f4 == -2 && eb->data->field_1f4 == -2))
	{
		if ((int)ea->data->field_1d8 < (int)eb->data->field_1d8)
			result = 1;
		else
			result = 0;
	}
	else if (ea->data->field_1f4 == 0 && eb->data->field_1f4 == 0)
	{
		if (!(ea->data->field_64 > eb->data->field_64))
			result = 0;
		else
			result = 1;
	}
	else
		result = 0;
	return result;
}

// FUNCTION: 0x4f9d30
int compare_competition_stage_cars(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *eb = *b;
	ENTITY_514 *ea = *a;
	unsigned char result;
	ENTITY_514 *xa = fn_get_entity_parent[ea->type][4](ea, 4);
	ENTITY_514 *xb = fn_get_entity_parent[eb->type][4](eb, 4);
	int va = xa->data->field_28;
	int vb = xb->data->field_28;

	va = va >= 0 && va < maximum_local_players;
	vb = vb >= 0 && vb < maximum_local_players;
	result = va < vb || (va <= vb && (int)ea->data->field_1d8 < (int)eb->data->field_1d8);
	return result;
}

// FUNCTION: 0x4f9df0
int compare_third_members(ELEM_8 **a, ELEM_8 **b)
{
	return (*a)->field_8 > (*b)->field_8;
}

// FUNCTION: 0x4f9e10
int compare_trigger_values(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;
	DATA_28 *da = (DATA_28 *)ea->data;
	DATA_28 *db = (DATA_28 *)eb->data;

	return da->field_28 < db->field_28;
}
