/* Object 358: small function(s) at 0x4d6430; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_mounting_create_functions(void);
extern void overload_mounting_destroy_functions(void);
extern void overload_mounting_list_functions(void);
extern void overload_mounting_update_functions(void);

// FUNCTION: 0x4d6430
void overload_mounting_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_MOUNTING);
	overload_mounting_create_functions();
	overload_mounting_destroy_functions();
	overload_mounting_list_functions();
	overload_mounting_update_functions();
}
