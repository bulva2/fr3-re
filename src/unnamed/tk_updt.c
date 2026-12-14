/* tk_updt.c (our file name, after FR2's layout): track entity update (empty). Registers itself in the per-type update table at 0x8e07f0. */

#include <entity.h>

// FUNCTION: 0x4efed0
void update_track_entity_fn(void)
{
}

// FUNCTION: 0x4efee0
void overload_track_update_functions(void)
{
	update_table_8e07f0[ENTITY_TYPE_TRACK] = update_track_entity_fn;
}
