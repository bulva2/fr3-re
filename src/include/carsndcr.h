/* carsound.c: creating the sounds of a car. The rest is in carsound.h. Header name is ours. */
#ifndef CARSNDCR_H
#define CARSNDCR_H

#include <entity.h>

typedef struct CAR_SOUND CAR_SOUND;

extern CAR_SOUND *create_car_sounds(ENTITY *car_en);

#endif
