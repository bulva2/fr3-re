/* Entity system, gh_funcs.c (our name, after FR2's file layout). Names from FR2's pattern; type 11 is FR3-only (unknown).
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern void overload_mobile_functions(int a);
extern void overload_ghost_create_functions(void);
extern void func_4e2160(void);
extern void func_4e23d0(void);
extern void func_4e26b0(void);
extern void func_4e2ec0(void);

// FUNCTION: 0x4e2400
void overload_ghost_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_GHOST);
	overload_ghost_create_functions();
	func_4e2160();
	func_4e23d0();
	func_4e26b0();
	func_4e2ec0();
}
