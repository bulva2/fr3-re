/* Entity system, ss_funcs.c (our name, after FR2's file layout). overload_session_functions is FR2's name. */

#include <entity.h>
#include <ent_data.h>
#include <gameflow.h>

extern void overload_session_create_functions(void);
extern void overload_session_destroy_functions(void);
extern void overload_session_list_functions(void);
extern void overload_session_update_functions(void);

// FUNCTION: 0x4ebed0
void overload_session_functions(void)
{
	overload_session_create_functions();
	overload_session_destroy_functions();
	overload_session_list_functions();
	overload_session_update_functions();
}

// FUNCTION: 0x4ebef0
int get_session_race_marshall_allowed(ENTITY *session)
{
	int gameplay_type = get_gameflow_race_state();

	if (((SESSION_ENTITY *)session->data)->number_of_players > 0)
	{
		if (gameplay_type == 6 || gameplay_type == 2 || gameplay_type == 4)
			return 0;
		return 1;
	}
	else
	{
		if (gameplay_type == 6 || gameplay_type == 4)
			return 0;
		return 1;
	}
}
