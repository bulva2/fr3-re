/* update entity destruction (up_dstry.c in FR2's layout; our file name).  */

#include <stddef.h>
#include <entity.h>
#include <safemem.h>
#include <gamepool.h>
#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))

// FUNCTION: 0x4d1de0
void destroy_update_entity_fn(ENTITY *en)
{
	void *data = en->data;

	func_4ee100(en, 0x19);
	func_4edf10(en, 0x19);
	func_4d2180(FIELD(en->data, 0x14, int), NULL);
	data_592174 = 0;
	safe_free(get_game_memory_pool(0x31), data);
	func_4ee610(en);
}

// FUNCTION: 0x4d1e30
void destroy_update_entity_family_fn(ENTITY *en)
{
	func_4ed9f0(en, 0x19);
	func_4ed9e0(en);
}

// FUNCTION: 0x4d1e50
void overload_update_destroy_functions(void)
{
	destroy_table_8db9c0[ENTITY_TYPE_UPDATE] = destroy_update_entity_fn;
	destroy_entity_family_functions[ENTITY_TYPE_UPDATE] = destroy_update_entity_family_fn;
	destroy_table_8dba58[ENTITY_TYPE_UPDATE] = destroy_update_entity_fn;
}
