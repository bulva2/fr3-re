/* The lights of a car's model. Header name is ours. */
#ifndef CARLIGHT_H
#define CARLIGHT_H

#include <app3d.h>

/* one of the lights of a car's model, in a list; its place is relative to the car */
typedef struct CAR_LIGHT_STRUCT
{
	SCENE_LIGHT *light;
	int flare;
	struct CAR_LIGHT_STRUCT *next;
} CAR_LIGHT;

#endif
