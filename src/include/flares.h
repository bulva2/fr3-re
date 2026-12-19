/* Light flares (\modules5\effects\flares.c); names are FR2's. */
#ifndef FLARES_H
#define FLARES_H

#include <rgb.h>
#include <vector.h>

typedef struct
{
	int sample_radius;
	unsigned int directional : 1;
	unsigned int distance_fade : 1;
	unsigned int fixed_size : 1;
	unsigned int occlude : 1;
	unsigned int zbuffer : 1;
	unsigned int bit5 : 1;
	float distance_fade_start;
	float distance_fade_end;
} FLARE_DATA;

typedef struct LIGHT_FLARE
{
	VECTOR world_position;
	VECTOR view_vector;
	VECTOR facing_vector;
	float size;
	float height;
	float unknown_38;
	int type;
	int sample_radius;
	int occlusion_slot;
	unsigned char directional : 1;
	unsigned char fixed_size : 1;
	unsigned char distance_fade : 1;
	unsigned char occlude : 1;
	unsigned char zbuffer : 1;
	unsigned char bit5 : 1;
	RGB_COLOUR col;
	struct LIGHT_FLARE *next;
} LIGHT_FLARE;

typedef struct
{
	char unknown[12];
} CAR_LIGHT_SLOT;

extern void initialise_light_flares(void);
extern void deinitialise_light_flares(void);
extern void reset_car_light_slots(void);
extern CAR_LIGHT_SLOT *get_car_light_slot(void);
extern int get_number_of_car_light_slots(void);
extern void reset_light_flares(void);
extern void add_light_flare(int type, VECTOR *position, VECTOR *facing, RGB_COLOUR col, float size, int occlusion_slot);

#endif
