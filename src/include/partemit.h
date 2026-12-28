/* \modules5\effects\partemit.c: the particle emitters. Header name is ours. */
#ifndef PARTEMIT_H
#define PARTEMIT_H

#include <parteff.h>
#include <vector.h>

#define NUM_PARTICLE_ANIM_TYPES 11

/* PARTICLE_EFFECT's growth to growth_origin, copied as one value. */
typedef struct
{
	unsigned char growth;
	unsigned char colour_change;
	unsigned char fade;
	unsigned char roll : 1;
	unsigned char growth_origin : 1;
} PARTICLE_ANIMATION;

typedef struct PARTICLE_STRUCT
{
	VECTOR position;
	VECTOR velocity;
	RGB_COLOUR start_colour;
	RGB_COLOUR end_colour;
	struct PARTICLE_EMITTER_TYPE_STRUCT *type;
	unsigned char texture_slot;
	unsigned char size_slot;
	unsigned char blend;
	float interpolant;
	float time;					/* left to live */
	float life;
	float ground;
	float size;
	float rotation;
	PARTICLE_ANIMATION animation;
	struct PARTICLE_STRUCT *succ;
} PARTICLE;

typedef struct PARTICLE_EMITTER_TYPE_STRUCT
{
	int active;
	PARTICLE_TYPE type;
	VECTOR position;
	VECTOR last_position;
	VECTOR direction;
	float speed;
	float time;					/* to the next particle */
	float spread;
	float rate;
	float life[MAX_PARTICLE_VALUES];
	float start_size[MAX_PARTICLE_VALUES];
	float end_size[MAX_PARTICLE_VALUES];
	RGB_COLOUR start_colour[MAX_PARTICLE_VALUES];
	RGB_COLOUR end_colour[MAX_PARTICLE_VALUES];
	int texture_slot;
	unsigned int number_of_sizes;
	unsigned int number_of_colours;
	unsigned int number_of_lives;
	unsigned int size_slot;
	unsigned int colour_slot;
	unsigned int life_slot;
	int moved;
	int data_a4;
	PARTICLE_ANIMATION animation;
	struct PARTICLE_EMITTER_STRUCT *emitter;
} PARTICLE_EMITTER_TYPE;

typedef struct PARTICLE_EMITTER_STRUCT
{
	PARTICLE_EMITTER_TYPE *types;
	PARTICLE *particles;
	VECTOR centre;
	float radius;
	unsigned int number_of_types;
	int maximum_number_of_types;
	int data_24;
	struct PARTICLE_EMITTER_STRUCT *pred;
	struct PARTICLE_EMITTER_STRUCT *succ;
} PARTICLE_EMITTER;

extern PARTICLE *allocate_particle(PARTICLE_EMITTER *emitter, PARTICLE_TYPE type);
extern void free_particle(PARTICLE *particle);

#endif
