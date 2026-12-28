/* \fr3\source\app3d\wheeleff.c: skid marks, smoke and dust of the wheels of a car. Header name is ours; names are FR2's where it has
   them. */
#ifndef WHEELEFF_H
#define WHEELEFF_H

#include <entity.h>

#define NUMBER_OF_WHEELS 4

/* One for each wheel of a car. */
typedef struct
{
	int status;				/* the tyre mark being made, a TYREMARK_TYPES */
	float skid_delay;
	float smoke_strength;
	struct TYREMARK_STRUCT *skid;
	struct GROUND_ELEVATION_CACHE_STRUCT *terrain_cache;
	void *emitter;
	void *grass_emitter;
	void *sand_emitter;
	void *sand_low_emitter;
	void *mud_emitter;
	void *mud_low_emitter;
	void *stream_emitter;
	void *rubber_emitter;
	void *snow_emitter;
	void *snow_low_emitter;
} WHEEL_EFFECT_DATA;

extern void update_car_wheel_effects(ENTITY *car_en);
extern WHEEL_EFFECT_DATA *create_car_wheel_effect_data(void);
extern void destroy_car_wheel_effect_data(WHEEL_EFFECT_DATA *wheel_effect_data);
extern void reset_car_wheel_effect_data(WHEEL_EFFECT_DATA *wheel_effect_data);

#endif
