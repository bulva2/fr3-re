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
extern GET_DATA_FN data_8de910[];

// FUNCTION: 0x4f9b70
void func_4f9b70(void *data, int count, int size, char (*compare)(void *, void *))
{
	char temp[0x80];
	int max_offset;
	int offset;
	int i;
	char *prev;
	char *cur;
	int swapped;

	if (count <= 1)
		return;
	max_offset = (count - 1) * size;
	i = 0;
	while (i < count - 1)
	{
		swapped = 0;
		for (offset = size; offset <= max_offset; offset += size)
		{
			prev = (char *)data + (offset - size);
			cur = (char *)data + offset;
			if (compare(cur, prev))
			{
				memcpy(temp, cur, size);
				memcpy(cur, prev, size);
				memcpy(prev, temp, size);
				swapped = 1;
			}
		}
		if (!swapped)
			break;
		i++;
	}
}

// FUNCTION: 0x4f9c50
int FUN_004f9c50(int *a, int *b)
{
	return *a > *b;
}

// FUNCTION: 0x4f9c70
int FUN_004f9c70(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;
	DATA_68 *da = (DATA_68 *)ea->data;
	DATA_68 *db = (DATA_68 *)eb->data;

	return da->field_68 > db->field_68;
}

// FUNCTION: 0x4f9c90
int FUN_004f9c90(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;

	if (((ENTITY_DATA *)ea->data)->field_1f4 > ((ENTITY_DATA *)eb->data)->field_1f4)
		return 1;
	if (((ENTITY_DATA *)ea->data)->field_1f4 == 1 && ((ENTITY_DATA *)eb->data)->field_1f4 == 1)
		return ((ENTITY_DATA *)ea->data)->field_1d8 < ((ENTITY_DATA *)eb->data)->field_1d8;
	if (((ENTITY_DATA *)ea->data)->field_1f4 == -2 && ((ENTITY_DATA *)eb->data)->field_1f4 == -2)
		return ((ENTITY_DATA *)ea->data)->field_1d8 < ((ENTITY_DATA *)eb->data)->field_1d8;
	if (((ENTITY_DATA *)ea->data)->field_1f4 == 0 && ((ENTITY_DATA *)eb->data)->field_1f4 == 0)
		return ((ENTITY_DATA *)ea->data)->field_64 > ((ENTITY_DATA *)eb->data)->field_64;
	return 0;
}

// FUNCTION: 0x4f9d30
int FUN_004f9d30(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;
	ENTITY_514 *xa = data_8de910[ea->type * 34](ea, 4);
	ENTITY_514 *xb = data_8de910[eb->type * 34](eb, 4);
	int va = ((ENTITY_DATA *)xa->data)->field_28;
	int vb = ((ENTITY_DATA *)xb->data)->field_28;

	if (va < 0 || va >= data_582ab0)
		va = 0;
	else
		va = 1;
	if (vb < 0 || vb >= data_582ab0)
		vb = 0;
	else
		vb = 1;
	if (va < vb)
		return 1;
	if (va > vb)
		return 0;
	return ((ENTITY_DATA *)ea->data)->field_1d8 < ((ENTITY_DATA *)eb->data)->field_1d8;
}

// FUNCTION: 0x4f9df0
int FUN_004f9df0(ELEM_8 **a, ELEM_8 **b)
{
	return (*a)->field_8 > (*b)->field_8;
}

// FUNCTION: 0x4f9e10
int func_4f9e10(ENTITY_514 **a, ENTITY_514 **b)
{
	ENTITY_514 *ea = *a;
	ENTITY_514 *eb = *b;
	DATA_28 *da = (DATA_28 *)ea->data;
	DATA_28 *db = (DATA_28 *)eb->data;

	return da->field_28 < db->field_28;
}
