/* Object 514 (original file name unknown): bubble sort and element comparators for triggers and race standings. */

#include <string.h>
#include <flag582ab0.h>
#include <ent_data.h>
#include <entity.h>

typedef struct
{
	char pad0[8];
	float field_8;
} ELEM_8;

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
int compare_car_interpolants(ENTITY **a, ENTITY **b)
{
	ENTITY *ea = *a;
	ENTITY *eb = *b;
	CAR_ENTITY *da = ea->data;
	CAR_ENTITY *db = eb->data;

	return da->interpolant > db->interpolant;
}

// FUNCTION: 0x4f9c90
int compare_car_race_positions(ENTITY **a, ENTITY **b)
{
	ENTITY *eb = *b;
	ENTITY *ea = *a;
	unsigned char result;

	if (((CAR_ENTITY *)ea->data)->finished_flag > ((CAR_ENTITY *)eb->data)->finished_flag)
		result = 1;
	else if ((((CAR_ENTITY *)ea->data)->finished_flag == 1 && ((CAR_ENTITY *)eb->data)->finished_flag == 1) || (((CAR_ENTITY *)ea->data)->finished_flag == -2 && ((CAR_ENTITY *)eb->data)->finished_flag == -2))
	{
		if ((int)((CAR_ENTITY *)ea->data)->position < (int)((CAR_ENTITY *)eb->data)->position)
			result = 1;
		else
			result = 0;
	}
	else if (((CAR_ENTITY *)ea->data)->finished_flag == 0 && ((CAR_ENTITY *)eb->data)->finished_flag == 0)
	{
		if (!(((CAR_ENTITY *)ea->data)->total_interpolant > ((CAR_ENTITY *)eb->data)->total_interpolant))
			result = 0;
		else
			result = 1;
	}
	else
		result = 0;
	return result;
}

// FUNCTION: 0x4f9d30
int compare_competition_stage_cars(ENTITY **a, ENTITY **b)
{
	ENTITY *eb = *b;
	ENTITY *ea = *a;
	unsigned char result;
	ENTITY *driver_a = fn_get_entity_parent[ea->type][LIST_TYPE_CAR](ea, LIST_TYPE_CAR);
	ENTITY *driver_b = fn_get_entity_parent[eb->type][LIST_TYPE_CAR](eb, LIST_TYPE_CAR);
	int va = ((DRIVER_ENTITY *)driver_a->data)->player_index;
	int vb = ((DRIVER_ENTITY *)driver_b->data)->player_index;

	va = va >= 0 && va < maximum_local_players;
	vb = vb >= 0 && vb < maximum_local_players;
	result = va < vb || (va <= vb && (int)((CAR_ENTITY *)ea->data)->position < (int)((CAR_ENTITY *)eb->data)->position);
	return result;
}

// FUNCTION: 0x4f9df0
int compare_third_members(ELEM_8 **a, ELEM_8 **b)
{
	return (*a)->field_8 > (*b)->field_8;
}

// FUNCTION: 0x4f9e10
int compare_trigger_values(ENTITY **a, ENTITY **b)
{
	ENTITY *ea = *a;
	ENTITY *eb = *b;
	TRIGS_ENTITY *da = ea->data;
	TRIGS_ENTITY *db = eb->data;

	return da->interpolant < db->interpolant;
}
