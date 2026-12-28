/* The functions each type of entity puts into the function tables (en_funcs.c): creating, updating, drawing and destroying it. Header
   name is ours. */
#ifndef OVERLOAD_H
#define OVERLOAD_H

extern void overload_director_create_functions(void);
extern void overload_director_destroy_functions(void);
extern void overload_car_functions(void);
extern void overload_ghost_destroy_functions(void);
extern void overload_ghost_update_functions(void);
extern void overload_mounting_update_functions(void);
extern void overload_obstacle_update_functions(void);
extern void overload_session_functions(void);
extern void overload_update_create_functions(void);
extern void overload_sound_effect_create_functions(void);
extern void overload_sound_effect_destroy_functions(void);
extern void overload_sound_effect_update_functions(void);
extern void overload_driver_update_functions(void);
extern void overload_bonus_create_functions(void);
extern void overload_bonus_draw_functions(void);
extern void overload_bonus_destroy_functions(void);
extern void overload_bonus_functions(void);
extern void overload_bonus_update_functions(void);
extern void overload_camera_destroy_functions(void);
extern void overload_camera_functions(void);
extern void overload_camera_update_functions(void);
extern void overload_car_draw_functions(void);
extern void overload_driver_create_functions(void);
extern void overload_driver_destroy_functions(void);
extern void overload_director_functions(void);
extern void overload_director_update_functions(void);
extern void overload_ghost_create_functions(void);
extern void overload_ghost_draw_functions(void);
extern void overload_ghost_functions(void);
extern void overload_gameplay_create_functions(void);
extern void overload_gameplay_destroy_functions(void);
extern void overload_gameplay_functions(void);
extern void overload_gameplay_update_functions(void);
extern void overload_mounting_create_functions(void);
extern void overload_mounting_destroy_functions(void);
extern void overload_mounting_functions(void);
extern void overload_vehicle_functions(int a);
extern void overload_obstacle_draw_functions(void);
extern void overload_obstacle_destroy_functions(void);
extern void overload_obstacle_functions(void);
extern void overload_sector_create_functions(void);
extern void overload_sector_destroy_functions(void);
extern void overload_sector_functions(void);
extern void overload_sound_effect_functions(void);
extern void overload_session_create_functions(void);
extern void overload_session_destroy_functions(void);
extern void overload_track_create_functions(void);
extern void overload_track_destroy_functions(void);
extern void overload_track_functions(void);
extern void overload_track_update_functions(void);
extern void overload_team_create_functions(void);
extern void overload_team_destroy_functions(void);
extern void overload_team_functions(void);
extern void overload_team_update_functions(void);
extern void overload_trigs_create_functions(void);
extern void overload_trigs_destroy_functions(void);
extern void overload_trigs_functions(void);
extern void overload_trigs_update_functions(void);
extern void overload_update_destroy_functions(void);
extern void overload_update_functions(void);
extern void overload_world_create_functions(void);
extern void overload_world_destroy_functions(void);
extern void overload_world_functions(void);

#endif
