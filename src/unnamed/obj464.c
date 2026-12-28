/* Entity system, object 464: small team entity functions; original names and file unknown (names are addresses). */

#include <entity.h>

#include <stddef.h>
#include <safemem.h>
#include <gamepool.h>

#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
extern char (*data_8e10a0)[64];

// FUNCTION: 0x4eeb20
void func_4eeb20(void)
{
}

// FUNCTION: 0x4eeb30
void func_4eeb30(void)
{
	safe_free(get_game_memory_pool(0x2e), data_8e10a0);
	data_8e10a0 = NULL;
}

// FUNCTION: 0x4eeb50
void *func_4eeb50(ENTITY *en)
{
	return data_8e10a0[FIELD(en->data, 0x2c, int)];
}

// FUNCTION: 0x4eeb70
void *func_4eeb70(ENTITY *en)
{
	return func_4eeb50(en);
}
