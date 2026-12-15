/* Track surface types (db_track.c), also read by db_car.c. Header name ours. */
#ifndef SURFACE_H
#define SURFACE_H

typedef struct SURFACE_STRUCT
{
	int rumble_type;
	int type;
	char material;
	char surface_scale_bumps;
	char valid_racing_surface;
	float friction;
	float drag;
	float bump_amplitude;
	float bump_frequency;
	float wetness;
	float surface_ai_grip_modifier;
} SURFACE_STRUCT;

extern SURFACE_STRUCT *get_database_track_surface_info_data(int index);

#endif
