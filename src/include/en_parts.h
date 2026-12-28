/* Functions of one type of entity that another of its files uses. Header name is ours. */
#ifndef EN_PARTS_H
#define EN_PARTS_H

#include <entity.h>

extern void destroy_ghost_parts(ENTITY *en);
extern void record_ghost_key(ENTITY *en);
extern void update_mounting(ENTITY *mounting_en, int force);
extern void release_obstacle_physics_cube(ENTITY *en, int a, int b);
extern int get_car_passed_interpolant(ENTITY *en, float interpolant);
extern int get_session_race_marshall_allowed(ENTITY *session);
extern void set_show_static_wheels_flag(int flag);
extern void load_sound_effect_banks(void);

#endif
