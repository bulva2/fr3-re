/* Object 452: original names and file unknown (names are addresses). */

#include <entity.h>

// FUNCTION: 0x4ee3e0
void default_update_entity(void)
{
}

// FUNCTION: 0x4ee3f0
void initialise_entity_update_default_functions(void)
{
	int i;

	for (i = 0; i < 19; i++)
		fn_update_entity[i] = default_update_entity;
}
