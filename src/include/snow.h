/* Falling snow (snow.c, drawn by snowdraw.c). Header name is ours. */
#ifndef _SNOW_H
#define _SNOW_H

#include <vector.h>

typedef struct
{
	VECTOR position;
	VECTOR velocity;
	float ground_height;
	float age;
	float size;
} SNOW_PARTICLE;

/* The snow around one player. */
typedef struct
{
	SNOW_PARTICLE *particles;
	VECTOR velocity;
	int data_14;
	int number_of_particles;
	VECTOR position;
	void *texture;
} SNOW_SYSTEM;

extern void initialise_snow_renderer(void);
extern void deinitialise_snow_renderer(void);
extern void draw_snow(SNOW_SYSTEM *snow);
extern void initialise_snow(int number);
extern void deinitialise_snow(void);
extern void update_snow(int number_of_players, VECTOR **positions, float delta_time);
extern void draw_player_snow(int player);
extern void set_snow_texture(void *texture);
extern void set_snow_density(float density);

#endif
