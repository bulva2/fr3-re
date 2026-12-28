/* The list functions each type of entity puts into the function tables (the *_list.c files). Header name is ours. */
#ifndef OVERLIST_H
#define OVERLIST_H

extern void overload_bonus_list_functions(void);
extern void overload_camera_list_functions(void);
extern void overload_car_list_functions(void);
extern void overload_director_list_functions(void);
extern void overload_driver_list_functions(void);
extern void overload_gameplay_list_functions(void);
extern void overload_ghost_list_functions(void);
extern void overload_mounting_list_functions(void);
extern void overload_obstacle_list_functions(void);
extern void overload_sector_list_functions(void);
extern void overload_session_list_functions(void);
extern void overload_sound_effect_list_functions(void);
extern void overload_team_list_functions(void);
extern void overload_track_list_functions(void);
extern void overload_trigs_list_functions(void);
extern void overload_update_list_functions(void);
extern void overload_world_list_functions(void);
extern void overload_mobile_list_functions(int type);

#endif
