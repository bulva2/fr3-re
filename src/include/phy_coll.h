/* \fr3\source\physics\phy_coll.c: collisions between rigid bodies, the ground, the track's walls and the obstacles. The function
   names are FR2's where it has them (header name too), the member names of the bodies are from phy_dbg.c's printed text. */
#ifndef PHY_COLL_H
#define PHY_COLL_H

#include <vector.h>
#include <entity.h>
#include <linklist.h>
#include <physics.h>

#define NUMBER_OF_WHEELS 4
#define MAX_NUMBER_OF_COLLISION_SPHERES 30
#define NUMBER_OF_RIGID_BODY_LISTS 10

/* how a body touches something: set by physics_set_collision_type(), which shifts it left by one bit for the back, two for
   the left and three for the right */
#define COLLISION_TYPE_WALL 0x2
#define COLLISION_TYPE_NEAR_WALL 0x20
#define COLLISION_TYPE_BODY 0x200
#define COLLISION_TYPE_NEAR_BODY 0x2000

struct COLLISION_SPHERE_STRUCT;

extern void initialise_physics_collision_system(void);
extern void deinitialise_physics_collision_system(void);
extern void initialise_ground_surface_types(void);
extern void collision_check_with_ground(RIGID_BODY *rb, float delta_time);
extern void pre_check_cube_with_ground(RIGID_BODY *rb, float delta_time);
extern void pre_check_vehicle_with_ground(RIGID_BODY *rb, float delta_time);
extern void collision_check_rigid_body_rigid_body(RIGID_BODY *current_rb, LINKED_LIST_ELEMENT *current_element, LINKED_LIST *test_list,
	float delta_time);
extern void collision_check_rigid_body_wall(RIGID_BODY *rb, float delta_time);
extern void collision_check_rigid_body_and_obstacle_entities(void);
extern void check_cars_with_bonuses(void);
extern int collision_check_sphere_with_rigid_body(struct COLLISION_SPHERE_STRUCT *sphere, RIGID_BODY *rb, VECTOR *new_position);
extern void start_car_vibration(RIGID_BODY *rb);

#endif
