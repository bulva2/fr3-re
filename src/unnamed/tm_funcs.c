/* Entity system, tm_funcs.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

extern void overload_team_create_functions(void);
extern void overload_team_destroy_functions(void);
extern void overload_team_list_functions(void);
extern void overload_team_update_functions(void);

// FUNCTION: 0x4eeb80
void overload_team_functions(void)
{
	overload_team_create_functions();
	overload_team_destroy_functions();
	overload_team_list_functions();
	overload_team_update_functions();
}
