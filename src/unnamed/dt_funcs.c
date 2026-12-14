/* Object 402: small function(s) at 0x4e3d30; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_mobile_functions(int a);
extern void func_4e3770(void);
extern void func_4e3940(void);
extern void func_4e4700(void);
extern void func_4e5c80(void);

// FUNCTION: 0x4e3d30
void overload_director_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_DIRECTOR);
	func_4e3770();
	func_4e3940();
	func_4e4700();
	func_4e5c80();
}
