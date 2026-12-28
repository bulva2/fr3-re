/* \modules5\3d\3dobjvis.c: how large the 3D objects are. Header name is ours. */
#ifndef _3DOBJVIS_H
#define _3DOBJVIS_H

typedef struct
{
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(int id);
extern OBJECT_3D_BOUNDS *get_object_3d_shadow_bounding_box(int id);

#endif
