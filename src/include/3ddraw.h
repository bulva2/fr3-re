/* 3ddraw.c: draws a 3d object: its geometry or its hierarchy of sub objects, the solid surfaces at once and the translucent ones through
   a list that is drawn in depth order later. Header name is ours. */
#ifndef _3DDRAW_H
#define _3DDRAW_H

#include <3dgeobuf.h>
#include <inst3d.h>

extern void draw_3d_object(OBJECT_3D_INSTANCE *obj, float eye_distance);
extern void draw_translucent_objects(TRANSLUCENT_OBJECT *list, OBJECT_3D_INSTANCE *instance, float eye_distance);

#endif
