/* Object 402: small function(s) at 0x4e3d30; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_director_create_functions(void);
extern void func_4e3940(void);
extern void overload_director_list_functions(void);
extern void overload_director_update_functions(void);

// FUNCTION: 0x4e3d30
void overload_director_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_DIRECTOR);
	overload_director_create_functions();
	func_4e3940();
	overload_director_list_functions();
	overload_director_update_functions();
}
