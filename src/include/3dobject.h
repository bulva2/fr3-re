/* The light that the current 3d object is drawn with (3dobject.c). Header name is ours. */
#ifndef _3DOBJECT_H
#define _3DOBJECT_H

#include <vector.h>

/* known members only */
typedef struct
{
	VECTOR unknown_0[2];
	VECTOR direction;
	VECTOR unknown_30;
	VECTOR diffuse;
	VECTOR ambient;
	int unknown_60[3];

} OBJECT_3D_ENVIRONMENT_LIGHT;

#endif
