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

extern void initialise_particle_emitters(void);
extern PARTICLE_EMITTER *create_particle_emitter(char *name, int number_of_types);
extern PARTICLE_EMITTER_TYPE *add_particle_emitter_type(PARTICLE_EMITTER *emitter, PARTICLE_TYPE type);
extern void deinitialise_particle_emitters(void);
extern void destroy_particle_emitter(PARTICLE_EMITTER *emitter);
extern void particle_emitter_disable(PARTICLE_EMITTER_TYPE *type);
extern void remove_all_particles(void);
extern void reset_particle_emitter(PARTICLE_EMITTER *emitter);
extern void particle_emitter_enable(PARTICLE_EMITTER_TYPE *type);
extern void reset_particle_emitter_type(PARTICLE_EMITTER_TYPE *type);
extern void update_all_particle_emitters(float time, VECTOR *position, int unused);
extern void particle_emitter_set_velocity(PARTICLE_EMITTER_TYPE *type, VECTOR *velocity);
extern void particle_emitter_set_size(PARTICLE_EMITTER_TYPE *type, unsigned int slot, float start_size, float end_size);
extern void particle_emitter_set_spread(PARTICLE_EMITTER_TYPE *type, float spread);
extern void particle_emitter_set_rate(PARTICLE_EMITTER_TYPE *type, float rate);
extern void particle_emitter_set_life(PARTICLE_EMITTER_TYPE *type, unsigned int slot, float life);
extern void particle_emitter_set_position(PARTICLE_EMITTER_TYPE *type, VECTOR *position);
extern void particle_emitter_set_colour(PARTICLE_EMITTER_TYPE *type, unsigned int slot, RGB_COLOUR start_colour, RGB_COLOUR end_colour,
	int set_alpha);
extern void particle_emitter_set_growth(PARTICLE_EMITTER_TYPE *type, unsigned char growth);
extern PARTICLE_EMITTER *get_first_particle_emitter(void);

#endif
