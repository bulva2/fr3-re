/* Particles drawn as streaks (src/unnamed/streak.c), and the system of them that the sparks use (spark.c). All names are ours. */
#ifndef STREAK_H
#define STREAK_H

typedef struct
{
	VECTOR position;
	VECTOR velocity;
	VECTOR stretch;									/* the streak's direction and length */
	int active;
	float ground_y;
	float age;
	float brightness;
} STREAK_PARTICLE;

typedef struct
{
	STREAK_PARTICLE *particles;
	int unknown_4;
	float new_particles;							/* fraction of the next particle */
	int number_of_particles;						/* drawn */
	int first_new_particle;
	int last_new_particle;
	void *texture;
} STREAK_SYSTEM;

extern void initialise_streak_renderer(void);
extern void deinitialise_streak_renderer(void);
extern void draw_streaks(STREAK_SYSTEM *system);

#endif
