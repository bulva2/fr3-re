/* Object 328: small function(s) at 0x4d1e80; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_update_create_functions(void);
extern void overload_update_destroy_functions(void);
extern void overload_update_list_functions(void);

// FUNCTION: 0x4d1e80
void overload_update_functions(void)
{
	overload_update_create_functions();
	overload_update_destroy_functions();
	overload_update_list_functions();
	update_succ = 0;
}
