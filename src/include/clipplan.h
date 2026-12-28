/* The planes the view is cut off with (\modules5\3d\3dobjvis.c). Header name is ours. */
#ifndef CLIPPLAN_H
#define CLIPPLAN_H

typedef struct
{
	float x;
	float y;
	float z;
	float d;
} CLIP_PLANE;

extern CLIP_PLANE visibility_clip_planes[];

#endif
