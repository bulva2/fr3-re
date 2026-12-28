/* \modules5\3d\3dobjvis.c: whether an object instance is in view. Header name is ours. */
#ifndef INSTVIS_H
#define INSTVIS_H

#include <inst3d.h>

typedef enum
{
	OBJECT_3D_VISIBITY_ILLEGAL,
	OBJECT_3D_COMPLETELY_VISIBLE,
	OBJECT_3D_PARTIALLY_VISIBLE,
	OBJECT_3D_NOT_VISIBLE
} OBJECT_3D_VISIBILITY;

extern OBJECT_3D_VISIBILITY get_object_3d_instance_visibility(OBJECT_3D_INSTANCE *obj);

#endif
