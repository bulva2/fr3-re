/* update entity creation. */

#include <string.h>
#include <entity.h>
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern int get_game_memory_pool(int pool);
extern void *safe_malloc_aligned_memory(int pool, int size, int align);
extern ENTITY *func_4ee5d0(int type);
extern void func_4ed5d0(ENTITY *en, void *data);
extern void func_4d2180(int i, ENTITY *en);
extern int data_592174;
extern void initialise_update_entity(ENTITY *en);

// FUNCTION: 0x4d1d30
void func_4d1d30(void)
{
	int i;

	func_4d2180(0, NULL);
	for (i = 1; i < 14; i++)
	{
		ENTITY *en = create_entity(ENTITY_TYPE_UPDATE, 2);
		FIELD(en->data, 0x14, int) = i;
		func_4d2180(i, en);
	}
	data_592174 = 0;
}

// FUNCTION: 0x4d1d70
ENTITY *create_update_entity_fn(int type, void *data)
{
	ENTITY *en;

	en = func_4ee5d0(type);
	if (en)
	{
		en->type = type;
		en->data = safe_malloc_aligned_memory(get_game_memory_pool(0x31), 0x18, 0);
		memset(en->data, 0, 0x18);
		func_4ed5d0(en, data);
		initialise_update_entity(en);
	}
	return en;
}

// FUNCTION: 0x4d1dd0
void overload_update_create_functions(void)
{
	create_table_8db8d0[ENTITY_TYPE_UPDATE] = create_update_entity_fn;
}
