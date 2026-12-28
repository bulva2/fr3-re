/* entity function tables (FR2 en_funcs.c names); one overload_X_functions per type, in type order. */

#include <overload.h>
#include <entity.h>
#include <dr_funcs.h>

// FUNCTION: 0x4eda70
void initialise_entity_functions(void)
{
	initialise_entity_create_default_functions();
	initialise_entity_destroy_default_functions();
	initialise_entity_scan_default_functions();
	initialise_entity_visual_update_default_functions();
	initialise_entity_list_default_functions();
	initialise_entity_update_default_functions();
	overload_bonus_functions();
	overload_camera_functions();
	overload_car_functions();
	overload_director_functions();
	overload_driver_functions();
	overload_gameplay_functions();
	overload_ghost_functions();
	overload_mounting_functions();
	overload_obstacle_functions();
	overload_sector_functions();
	overload_session_functions();
	overload_sound_effect_functions();
	overload_team_functions();
	overload_track_functions();
	overload_trigs_functions();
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
