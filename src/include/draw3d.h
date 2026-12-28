/* draw3d.c: what the 3D side of the game draws each frame: the sectors and objects of the track, the cars, the particles and the effects
   on top of them. Header name is ours. */
#ifndef DRAW3D_H
#define DRAW3D_H

extern void draw_application_3d_scene(void);
extern void draw_application_3d_object_instance(void *instance);

#endif
