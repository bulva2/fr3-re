/* Entity system, gh_funcs.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <entity.h>

extern void overload_ghost_create_functions(void);
extern void overload_ghost_draw_functions(void);
extern void overload_ghost_destroy_functions(void);
extern void overload_ghost_list_functions(void);
extern void overload_ghost_update_functions(void);

// FUNCTION: 0x4e2400
void overload_ghost_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_GHOST);
	overload_ghost_create_functions();
	overload_ghost_draw_functions();
	overload_ghost_destroy_functions();
	overload_ghost_list_functions();
	overload_ghost_update_functions();
}
