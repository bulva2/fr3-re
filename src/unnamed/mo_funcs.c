/* Object 358: small function(s) at 0x4d6430; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_mobile_functions(int a);
extern void overload_mounting_create_functions(void);
extern void overload_mounting_destroy_functions(void);
extern void func_4d7020(void);
extern void func_4d82f0(void);

// FUNCTION: 0x4d6430
void overload_mounting_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_MOUNTING);
	overload_mounting_create_functions();
	overload_mounting_destroy_functions();
	func_4d7020();
	func_4d82f0();
}
