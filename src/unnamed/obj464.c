/* Entity system, object 464: small team entity functions; original names and file unknown (names are addresses). */

#include <entity.h>

#include <stddef.h>
#include <safemem.h>
#include <gamepool.h>

#define FIELD(p, off, T) (*(T *)((char *)(p) + (off)))
char (*team_table)[64];

// FUNCTION: 0x4eeb20
void team_stub_4eeb20(void)
{
}

// FUNCTION: 0x4eeb30
void free_team_table(void)
{
	safe_free(get_game_memory_pool(0x2e), team_table);
	team_table = NULL;
}

// FUNCTION: 0x4eeb50
void *get_team_table_entry(ENTITY *en)
{
	return team_table[FIELD(en->data, 0x2c, int)];
}

// FUNCTION: 0x4eeb70
void *get_team_entity_table_entry(ENTITY *en)
{
	return get_team_table_entry(en);
}
