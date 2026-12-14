/* entity function tables (FR2 en_funcs.c names); one overload_X_functions per type, in type order. */

extern void func_4ed6f0(void);
extern void func_4ed9a0(void);
extern void func_4ed880(void);
extern void func_4ed8a0(void);
extern void func_4edcc0(void);
extern void func_4ee3f0(void);
extern void overload_action_functions(void);
extern void overload_camera_functions(void);
extern void overload_car_functions(void);
extern void overload_director_functions(void);
extern void overload_driver_functions(void);
extern void overload_gameplay_functions(void);
extern void overload_ghost_functions(void);
extern void overload_mounting_functions(void);
extern void overload_obstacle_functions(void);
extern void overload_type11_functions(void);
extern void overload_session_functions(void);
extern void overload_sound_effect_functions(void);
extern void overload_team_functions(void);
extern void overload_timer_functions(void);
extern void overload_track_functions(void);
extern void overload_update_functions(void);
extern void overload_world_functions(void);

// FUNCTION: 0x4eda70
void initialise_entity_functions(void)
{
	func_4ed6f0();
	func_4ed9a0();
	func_4ed880();
	func_4ed8a0();
	func_4edcc0();
	func_4ee3f0();
	overload_action_functions();
	overload_camera_functions();
	overload_car_functions();
	overload_director_functions();
	overload_driver_functions();
	overload_gameplay_functions();
	overload_ghost_functions();
	overload_mounting_functions();
	overload_obstacle_functions();
	overload_type11_functions();
	overload_session_functions();
	overload_sound_effect_functions();
	overload_team_functions();
	overload_timer_functions();
	overload_track_functions();
	overload_update_functions();
	overload_world_functions();
}

// FUNCTION: 0x4edaf0
void reinitialise_entity_functions(void)
{
	initialise_entity_functions();
}

// FUNCTION: 0x4edb00
void deinitialise_entity_functions(void)
{
}
