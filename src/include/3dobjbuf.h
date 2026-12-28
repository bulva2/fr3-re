/* \modules5\3d\pc\3dobjbuf.c: the 3d objects of a scene, put into its render list and drawn from it. Header name is ours. */
#ifndef _3DOBJBUF_H
#define _3DOBJBUF_H

#include <3drelist.h>
#include <inst3d.h>

extern int insert_object_into_3d_scene(OBJECT_3D_INSTANCE *object);
extern void insert_nonzbuffered_scene_slot_into_3d_scene(SCENE_SLOT_DRAWING_LIST *object);
extern void draw_3d_scene(int draw_translucencies);
extern void draw_3d_translucent_scene(void);
extern void set_billboard_viewpoint(void);

#endif
