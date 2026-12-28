/* physcube.c: a pool of 20 physics cubes that obstacles borrow while they are knocked about. Header name is ours. */
#ifndef PHYSCUBE_H
#define PHYSCUBE_H

#include <physics.h>

extern void initialise_physics_cubes(void);
extern void free_physics_cubes(void);
extern RIGID_BODY *get_physics_cube(RIGID_BODY *current);
extern void release_physics_cube(RIGID_BODY *cube);

#endif
