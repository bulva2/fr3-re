/* Entity system, tm_team.c (our name): destroys all teams. Function name from FR2. */

#include <entity.h>

// FUNCTION: 0x4ee990
void destroy_team_entities(void)
{
	ENTITY *world_en = get_world_entity();
	ENTITY *team_en = fn_get_entity_first_child[world_en->type][LIST_TYPE_TEAM](world_en, LIST_TYPE_TEAM);

	while (team_en)
	{
		ENTITY *destroy_team = team_en;

		team_en = fn_get_entity_child_succ[team_en->type][LIST_TYPE_TEAM](team_en, LIST_TYPE_TEAM);
		destroy_entity(destroy_team);
	}
}
