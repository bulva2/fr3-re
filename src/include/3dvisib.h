/* \modules5\3d\3dobjvis.c: where a 3D object is relative to the view, and whether it can be seen. Header name is ours. */
#ifndef _3DVISIB_H
#define _3DVISIB_H

#include <3dobjdb.h>
#include <inst3d.h>
#include <vector.h>

extern void set_object_3d_instance_relative_position(OBJECT_3D_INSTANCE *obj);
extern void get_position_3d_relative_position(VECTOR *position, VECTOR *r);
extern VECTOR get_position_3d_view_position(VECTOR position);
extern int get_object_3d_outcode(OBJECT_3D *geometry, VIEWPOINT *vp, VECTOR *pos, int *outcode);
extern float get_object_3d_radius(int scene_id);
extern void initialise_3d_visibility_viewcone(void);
extern int get_3d_visibility_sphere(VECTOR *position, float radius);
extern int is_3d_sphere_visible(VECTOR position, float radius);

#endif
