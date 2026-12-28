/* The light that the current 3d object is drawn with (3dobject.c). Header name is ours. */
#ifndef _3DOBJECT_H
#define _3DOBJECT_H

#include <vector.h>

/* known members only */
typedef struct
{
	VECTOR position;
	VECTOR unread_10;
	VECTOR direction;
	VECTOR centre;
	VECTOR diffuse;
	VECTOR ambient;
	int unread_60[3];

} OBJECT_3D_ENVIRONMENT_LIGHT;

#endif
