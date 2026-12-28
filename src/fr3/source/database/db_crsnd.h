/* \fr3\source\database\db_crsnd.c: the engine sounds of a car. Header name and names are ours. */
#ifndef DB_CRSND_H
#define DB_CRSND_H

#include <gametype.h>

#define CAR_SOUND_NAME_LENGTH 64
#define NUMBER_OF_EDIT_POINTS 5

typedef struct CAR_SOUND_SAMPLE_STRUCT
{
	int type;
	float rpm_to_hz;
	float start_rpm;
	float max_volume;
	float edit_points[NUMBER_OF_EDIT_POINTS];
	struct CAR_SOUND_SAMPLE_STRUCT *next;
	struct CAR_SOUND_SAMPLE_STRUCT *prev;
} CAR_SOUND_SAMPLE;

typedef struct DATABASE_CAR_SOUND_STRUCT
{
	char bank[CAR_SOUND_NAME_LENGTH];
	char name[CAR_SOUND_NAME_LENGTH];
	float engine_pitch_modifier;
	float crossfade[NUM_CAR_CROSSFADE_TYPES][NUM_CAR_CROSSFADE_TYPES];
	CAR_SOUND_SAMPLE *samples;
} DATABASE_CAR_SOUND_STRUCT;

typedef DATABASE_CAR_SOUND_STRUCT DATABASE_CAR_SOUND;

extern float get_car_sound_sample_volume(CAR_SOUND_SAMPLE *sample, float rpm);
extern float calculate_crossfade_volume(float x, float *points, int squared);

extern void initialise_car_sound_database(void);
extern void deinitialise_car_sound_database(void);
extern void initialise_car_sound_database(void);
extern void deinitialise_car_sound_database(void);

#endif
