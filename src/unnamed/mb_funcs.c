/* Object 379: small function(s) at 0x4dc240; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_vehicle_functions(int a);

// FUNCTION: 0x4dc240
void overload_mobile_functions(int a)
{
	overload_mobile_entity_list_functions(a);
	overload_vehicle_functions(a);
}
