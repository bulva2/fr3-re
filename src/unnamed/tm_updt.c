/* tm_updt.c (our file name, after FR2's layout): team entity update (empty). Registers itself in the per-type update table at 0x8e07f0. */

#include <entity.h>

// FUNCTION: 0x4eef70
void update_team_entity_fn(void)
{
}

// FUNCTION: 0x4eef80
void overload_team_update_functions(void)
{
	update_table_8e07f0[ENTITY_TYPE_TEAM] = update_team_entity_fn;
}
