/* \modules5\effects\partemit.c: the particle emitters. An emitter has one or more types, each with its own effect, position and rate,
   and a list of the particles they made. Names are ours, some after FR2's particle_emitter_* functions. */

#include <math.h>
#include <string.h>
#include <debug.h>
#include <matrix.h>
#include <parteff.h>
#include <partsys.h>
#include <safemem.h>
#include <vector.h>
#include <partemit.h>

#define PI 3.14159265358979323846
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define SQUARE(x) ((x) * (x))
#define PARTICLE_RANDOM (random_number = (random_number * 0x196611 + 0x3c6ef35f) & 0xffff, (float)random_number * (1.0f / 65536.0f))

#define VECTOR_ADD(v, a) ((v).x += (a).x, (v).y += (a).y, (v).z += (a).z, (v).w += (a).w)
#define VECTOR_SCALE(v, s) ((v).x *= (s), (v).y *= (s), (v).z *= (s), (v).w *= (s))
#define VECTOR_COPY(v, a) ((v).x = (a).x, (v).y = (a).y, (v).z = (a).z, (v).w = (a).w)
#define VECTOR_SUBTRACT(v, a, b) ((v).x = (a).x - (b).x, (v).y = (a).y - (b).y, (v).z = (a).z - (b).z, (v).w = (a).w - (b).w)
#define VECTOR_OFFSET(v, s) ((v).x += (s), (v).y += (s), (v).z += (s), (v).w += (s))

typedef float (*PARTICLE_ANIM_FUNCTION)(float interpolant);

/* A particle to be made. */
typedef struct
{
	VECTOR position;
	VECTOR direction;
	PARTICLE_TYPE type;
	int texture_slot;
	int life_slot;
	float life;
	float spread;
	float speed;
	RGB_COLOUR start_colour;
	RGB_COLOUR end_colour;
	int size_slot;
	PARTICLE_ANIMATION animation;
} NEW_PARTICLE;

extern float particle_density;
extern void get_vector_from_heading_and_pitch(VECTOR *v, float a, float b);

PARTICLE_EMITTER *first_particle_emitter = NULL;

char unread_particle_table[0x180]; /* nothing reads it */
float create_particle_count;
PARTICLE_ANIM_FUNCTION particle_anim_functions[NUM_PARTICLE_ANIM_TYPES];

void remove_particle_emitter_types(PARTICLE_EMITTER *emitter);
void particle_emitter_disable(PARTICLE_EMITTER_TYPE *type);
void remove_particle_emitter_particles(PARTICLE_EMITTER *emitter);
void reset_particle_emitter_type(PARTICLE_EMITTER_TYPE *type);
void update_particle_emitter(PARTICLE_EMITTER_TYPE *type, float time, VECTOR *position, int unused);
void update_particles(PARTICLE_EMITTER *emitter, float time);
void update_particle_position(PARTICLE *particle, PARTICLE_EFFECT *effect, int movement, float time);
void create_particle(PARTICLE_EMITTER_TYPE *type, NEW_PARTICLE *new_particle, float time);
PARTICLE_EMITTER *allocate_particle_emitter(void);
float particle_anim_none(float interpolant);
float particle_anim_linear_up(float interpolant);
float particle_anim_linear_down(float interpolant);
float particle_anim_square_up_acc(float interpolant);
float particle_anim_square_up_dec(float interpolant);
float particle_anim_square_down(float interpolant);
float particle_anim_square_up_down_20(float interpolant);
float particle_anim_square_up_20(float interpolant);
float particle_anim_sin(float interpolant);
float particle_anim_sin_hs(float interpolant);
float particle_anim_sin_ramp_sustain(float interpolant);

// FUNCTION: 0x46d730
void initialise_particle_emitters(void)
{
	particle_anim_functions[PARTICLE_ANIM_NONE] = particle_anim_none;
	particle_anim_functions[PARTICLE_ANIM_LINEAR_UP] = particle_anim_linear_up;
	particle_anim_functions[PARTICLE_ANIM_LINEAR_DOWN] = particle_anim_linear_down;
	particle_anim_functions[PARTICLE_ANIM_SQUARE_UP_ACC] = particle_anim_square_up_acc;
	particle_anim_functions[PARTICLE_ANIM_SQUARE_UP_DEC] = particle_anim_square_up_dec;
	particle_anim_functions[PARTICLE_ANIM_SQUARE_DOWN] = particle_anim_square_down;
	particle_anim_functions[PARTICLE_ANIM_SQUARE_UP_DOWN_20] = particle_anim_square_up_down_20;
	particle_anim_functions[PARTICLE_ANIM_SQUARE_UP_20] = particle_anim_square_up_20;
	particle_anim_functions[PARTICLE_ANIM_SIN] = particle_anim_sin;
	particle_anim_functions[PARTICLE_ANIM_SIN_HS] = particle_anim_sin_hs;
	particle_anim_functions[PARTICLE_ANIM_SIN_RAMP_SUSTAIN] = particle_anim_sin_ramp_sustain;
}

// FUNCTION: 0x46d7c0
PARTICLE_EMITTER *create_particle_emitter(char *name, int number_of_types)
{
	PARTICLE_EMITTER *emitter = allocate_particle_emitter();

	emitter->types = safe_malloc_aligned_memory(particle_mem_pool, number_of_types * sizeof(PARTICLE_EMITTER_TYPE), 0);
	emitter->particles = NULL;
	emitter->maximum_number_of_types = number_of_types;
	return emitter;
}

// FUNCTION: 0x46d800
PARTICLE_EMITTER_TYPE *add_particle_emitter_type(PARTICLE_EMITTER *emitter, PARTICLE_TYPE type)
{
	unsigned int count;

	emitter->types[emitter->number_of_types].type = type;
	emitter->types[emitter->number_of_types].time = 0.0f;
	emitter->types[emitter->number_of_types].active = 0;
	emitter->types[emitter->number_of_types].emitter = emitter;
	emitter->types[emitter->number_of_types].spread = particle_effects[type.index].spread;
	emitter->types[emitter->number_of_types].rate = particle_effects[type.index].rate;
	emitter->types[emitter->number_of_types].texture_slot = particle_effects[type.index].texture_slot;
	emitter->types[emitter->number_of_types].number_of_sizes = particle_effects[type.index].number_of_sizes;
	emitter->types[emitter->number_of_types].number_of_colours = particle_effects[type.index].number_of_colours;
	emitter->types[emitter->number_of_types].number_of_lives = particle_effects[type.index].number_of_lives;
	emitter->types[emitter->number_of_types].size_slot = 0;
	emitter->types[emitter->number_of_types].colour_slot = 0;
	emitter->types[emitter->number_of_types].life_slot = 0;
	emitter->types[emitter->number_of_types].animation = *(PARTICLE_ANIMATION *)&particle_effects[type.index].growth;
	emitter->types[emitter->number_of_types].moved = 0;
	for (count = 0; count < particle_effects[type.index].number_of_sizes; count++)
	{
		emitter->types[emitter->number_of_types].start_size[count] = particle_effects[type.index].start_size[count];
		emitter->types[emitter->number_of_types].end_size[count] = particle_effects[type.index].end_size[count];
	}
	for (count = 0; count < particle_effects[type.index].number_of_colours; count++)
	{
		emitter->types[emitter->number_of_types].start_colour[count] = particle_effects[type.index].start_colour[count];
		emitter->types[emitter->number_of_types].end_colour[count] = particle_effects[type.index].end_colour[count];
	}
	for (count = 0; count < particle_effects[type.index].number_of_lives; count++)
		emitter->types[emitter->number_of_types].life[count] = particle_effects[type.index].life[count];
	return &emitter->types[emitter->number_of_types++];
}

// FUNCTION: 0x46db30
void deinitialise_particle_emitters(void)
{
}

// FUNCTION: 0x46db40
void remove_particle_emitter_types(PARTICLE_EMITTER *emitter)
{
	unsigned int count;

	for (count = 0; count < emitter->number_of_types; count++)
		particle_emitter_disable(&emitter->types[count]);
	emitter->number_of_types = 0;
}

// FUNCTION: 0x46db80
void destroy_particle_emitter(PARTICLE_EMITTER *emitter)
{
	remove_particle_emitter_particles(emitter);
	remove_particle_emitter_types(emitter);
	if (emitter->pred)
		emitter->pred->succ = emitter->succ;
	else
		first_particle_emitter = emitter->succ;
	if (emitter->succ)
		emitter->succ->pred = emitter->pred;
	safe_free(particle_mem_pool, emitter->types);
	safe_free(particle_mem_pool, emitter);
}

// FUNCTION: 0x46dbe0
void particle_emitter_disable(PARTICLE_EMITTER_TYPE *type)
{
	type->active = 0;
}

// FUNCTION: 0x46dbf0
void remove_all_particles(void)
{
	PARTICLE_EMITTER *emitter = first_particle_emitter;

	while (emitter)
	{
		remove_particle_emitter_particles(emitter);
		emitter = emitter->succ;
	}
}

// FUNCTION: 0x46dc10
void remove_particle_emitter_particles(PARTICLE_EMITTER *emitter)
{
	while (emitter->particles)
	{
		PARTICLE *particle = emitter->particles;

		emitter->particles = particle->succ;
		particle->succ = NULL;
		free_particle(particle);
	}
}

// FUNCTION: 0x46dc40
void reset_particle_emitter(PARTICLE_EMITTER *emitter)
{
	unsigned int count;

	for (count = 0; count < emitter->number_of_types; count++)
		reset_particle_emitter_type(&emitter->types[count]);
}

// FUNCTION: 0x46dc70
void particle_emitter_enable(PARTICLE_EMITTER_TYPE *type)
{
	type->active = 1;
}

// FUNCTION: 0x46dc80
void reset_particle_emitter_type(PARTICLE_EMITTER_TYPE *type)
{
	type->active = 0;
	type->moved = 0;
}

// FUNCTION: 0x46dca0
void update_all_particle_emitters(float time, VECTOR *position, int unused)
{
	PARTICLE_EMITTER *emitter = first_particle_emitter;

	while (emitter)
	{
		unsigned int count;

		for (count = 0; count < emitter->number_of_types; count++)
			update_particle_emitter(&emitter->types[count], time, position, unused);
		update_particles(emitter, time);
		emitter = emitter->succ;
	}
}

/* Makes the particles that are due, each where the type was at that time. */
// FUNCTION: 0x46dd00
void update_particle_emitter(PARTICLE_EMITTER_TYPE *type, float time, VECTOR *position, int unused)
{
	VECTOR movement;
	VECTOR velocity;
	VECTOR distance;
	NEW_PARTICLE new_particle;
	float age;
	float squared_distance;

	if (time <= 0.0f)
		return;
	if (!type->active)
		return;
	if (position && particle_effects[type->type.index].update_radius_squared)
	{
		VECTOR_SUBTRACT(distance, type->position, *position);
		squared_distance = vector_xyz_sqr_magnitude(&distance);
		if (squared_distance > particle_effects[type->type.index].update_radius_squared)
			return;
	}
	if (type->moved)
	{
		VECTOR_SUBTRACT(velocity, type->last_position, type->position);
	}
	else
	{
		velocity.x = 0.0f;
		velocity.y = 0.0f;
		velocity.z = 0.0f;
		velocity.w = 0.0f;
	}
	VECTOR_SCALE(velocity, 1.0f / time);
	type->time -= time;
	if (type->time <= 0.0f && type->rate > 0.0f)
	{
		while (type->time < 0.0f)
		{
			age = -type->time;
			new_particle.type = type->type;
			new_particle.spread = type->spread;
			new_particle.texture_slot = type->texture_slot;
			new_particle.speed = type->speed;
			new_particle.size_slot = type->size_slot;
			new_particle.life_slot = type->life_slot;
			new_particle.life = type->life[type->life_slot];
			new_particle.start_colour = type->start_colour[type->colour_slot];
			new_particle.end_colour = type->end_colour[type->colour_slot];
			new_particle.animation = type->animation;
			type->size_slot++;
			if (type->size_slot == type->number_of_sizes)
				type->size_slot = 0;
			type->colour_slot++;
			if (type->colour_slot == type->number_of_colours)
				type->colour_slot = 0;
			type->life_slot++;
			if (type->life_slot == type->number_of_lives)
				type->life_slot = 0;
			VECTOR_COPY(new_particle.position, type->position);
			VECTOR_COPY(new_particle.direction, type->direction);
			movement.x = type->direction.x * type->speed + velocity.x;
			movement.y = type->direction.y * type->speed + velocity.y;
			movement.z = type->direction.z * type->speed + velocity.z;
			movement.w = type->direction.w * type->speed + velocity.w;
			new_particle.position.x += movement.x * age;
			new_particle.position.y += movement.y * age;
			new_particle.position.z += movement.z * age;
			new_particle.position.w += movement.w * age;
			create_particle(type, &new_particle, age);
			type->time += 1.0f / type->rate;
		}
	}
	VECTOR_COPY(type->last_position, type->position);
	type->moved = 1;
}

/* Moves an emitter's particles, removes the old ones and works out the sphere around the rest. */
// source uncertain: the limits written with named variables and the size kept in `clamped` only move stack slots
// FUNCTION: 0x46e020
void update_particles(PARTICLE_EMITTER *emitter, float time)
{
	PARTICLE_EFFECT *effect;
	PARTICLE *pred;
	VECTOR minimum;
	VECTOR maximum;
	PARTICLE *succ;
	PARTICLE *particle;
	float half_size;

	particle = emitter->particles;
	minimum.x = 0.0f;
	minimum.y = 0.0f;
	minimum.z = 0.0f;
	maximum.x = minimum.x;
	pred = NULL;
	minimum.w = 1.0f;
	maximum.y = minimum.y;
	maximum.w = minimum.w;
	maximum.z = minimum.z;
	if (particle)
	{
		VECTOR particle_maximum;
		float growth;
		float highest_y;

		minimum = particle->position;
		maximum = particle->position;
		half_size = particle->size * 0.5f;
		VECTOR_OFFSET(maximum, half_size);
		VECTOR_OFFSET(minimum, -half_size);
		while (particle)
		{
			float interpolant;

			succ = particle->succ;
			if (particle->time <= 0.0f)
			{
				if (pred)
					pred->succ = succ;
				else
					emitter->particles = succ;
				particle->succ = NULL;
				free_particle(particle);
			}
			else
			{
				VECTOR particle_minimum;
				float size;
				float lowest_w;
				float lowest_y;
				float clamped;
				float highest_z;

				effect = &particle_effects[particle->type->type.index];
				if (particle->time < particle->life)
					update_particle_position(particle, effect, 0, time);
				interpolant = 1.0f - particle->time / particle->life;
				clamped = CLAMP(interpolant, 0.0f, 1.0f);
				particle->interpolant = clamped;
				growth = particle_anim_functions[particle->animation.growth](clamped);
				if (effect->bounce && particle->position.y < particle->ground)
				{
					particle->position.y = particle->ground;
					particle->velocity.y = -(particle->velocity.y * 0.4f);
				}
				clamped = particle->size;
				half_size = 0.0f;
				if (effect->growth)
					size = (particle->type->end_size[particle->size_slot] - particle->type->start_size[particle->size_slot]) * growth +
						particle->type->start_size[particle->size_slot];
				else
					size = particle->type->start_size[particle->size_slot];
				particle->size = size;
				if (effect->growth_origin)
					particle->position.y += (size - clamped);
				particle_minimum = particle->position;
				half_size = size * 0.5f;
				particle_maximum = particle_minimum;
				VECTOR_OFFSET(particle_maximum, half_size);
				VECTOR_OFFSET(particle_minimum, -half_size);
				minimum.x = MIN(minimum.x, particle_minimum.x);
				if (minimum.y < particle_minimum.y)
					lowest_y = minimum.y;
				else
					lowest_y = particle_minimum.y;
				minimum.y = lowest_y;
				minimum.z = MIN(minimum.z, particle_minimum.z);
				if (minimum.w < particle_minimum.w)
					lowest_w = minimum.w;
				else
					lowest_w = particle_minimum.w;
				minimum.w = lowest_w;
				maximum.x = MAX(maximum.x, particle_maximum.x);
				if (maximum.y > particle_maximum.y)
					highest_y = maximum.y;
				else
					highest_y = particle_maximum.y;
				maximum.y = highest_y;
				highest_z = maximum.z > particle_maximum.z ? maximum.z : particle_maximum.z;
				maximum.z = highest_z;
				maximum.w = MAX(maximum.w, particle_maximum.w);
				particle->time -= time;
				pred = particle;
			}
			particle = succ;
		}
	}
	minimum.x = (minimum.x + maximum.x) * 0.5f;
	minimum.y = (minimum.y + maximum.y) * 0.5f;
	minimum.z = (minimum.z + maximum.z) * 0.5f;
	minimum.w = (minimum.w + maximum.w) * 0.5f;
	VECTOR_COPY(emitter->centre, minimum);
	emitter->radius = vector_xyz_range(&minimum, &maximum);
}

// FUNCTION: 0x46e500
void update_particle_position(PARTICLE *particle, PARTICLE_EFFECT *effect, int movement, float time)
{
	float drag = 0.0f;
	VECTOR change;
	float gravity;

	if (effect->drag)
		drag = time * 1.8f;
	switch (movement)
	{
		case 0:
			particle->position.x += particle->velocity.x * time;
			particle->position.y += particle->velocity.y * time;
			particle->position.z += particle->velocity.z * time;
			particle->position.w += particle->velocity.w * time;
			change.x = particle->velocity.x * drag;
			gravity = effect->gravity * time;
			change.z = particle->velocity.z * drag;
			change.w = particle->velocity.w * drag;
			particle->velocity.x -= change.x;
			particle->velocity.y -= gravity;
			particle->velocity.z -= change.z;
			particle->velocity.w -= change.w;
			break;
		case 1:
#line 875 "\modules5\effects\partemit.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Parametric particle effects aren't properly implemented yet");
			break;
		default:
#line 893 "\modules5\effects\partemit.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown particle movement type");
			break;
	}
}

// FUNCTION: 0x46e620
void create_particle(PARTICLE_EMITTER_TYPE *type, NEW_PARTICLE *new_particle, float time)
{
	float heading;
	float pitch;
	PARTICLE *particle;

	create_particle_count += 1.0f;
	if (create_particle_count < 1.0f / particle_density)
		return;
	create_particle_count = 0.0f;
	particle = allocate_particle(type->emitter, new_particle->type);
	if (!particle)
		return;
	particle->time = new_particle->life - time;
	particle->life = new_particle->life;
	particle->texture_slot = new_particle->texture_slot;
	particle->type = type;
	particle->animation = new_particle->animation;
	if (particle_effects[new_particle->type.index].zwrite)
	{
		if (particle_effects[new_particle->type.index].additive)
			particle->blend = 1;
		else
			particle->blend = 0;
	}
	else
	{
		if (particle_effects[new_particle->type.index].additive)
			particle->blend = 2;
		else
			particle->blend = 3;
	}
	particle->size_slot = new_particle->size_slot;
	VECTOR_COPY(particle->position, new_particle->position);
	VECTOR_COPY(particle->velocity, new_particle->direction);
	particle->velocity.x = new_particle->speed * particle->velocity.x;
	particle->velocity.y = new_particle->speed * particle->velocity.y;
	particle->velocity.z = new_particle->speed * particle->velocity.z;
	particle->velocity.w = new_particle->speed * particle->velocity.w;
	particle->ground = new_particle->position.y;
	if (new_particle->spread > 0.0f)
	{
		VIEWPOINT attitude;
		VECTOR velocity;

		heading = (PARTICLE_RANDOM - 0.5f) * new_particle->spread * 2.0f;
		pitch = (PARTICLE_RANDOM - 0.5f) * new_particle->spread * 2.0f;
		get_4d_matrix_from_unit_vector(&attitude, &new_particle->direction);
		attitude.position.x = 0.0f;
		attitude.position.y = 0.0f;
		attitude.position.z = 0.0f;
		attitude.position.w = 1.0f;
		get_vector_from_heading_and_pitch(&velocity, heading, pitch);
		VECTOR_SCALE(velocity, new_particle->speed);
		multiply_4d_matrix_vector(&particle->velocity, &attitude, &velocity);
	}
	if (particle_effects[new_particle->type.index].roll)
		particle->rotation = PARTICLE_RANDOM * 6.2f;
	else
		particle->rotation = 0.0f;
	particle->start_colour = new_particle->start_colour;
	particle->end_colour = new_particle->end_colour;
	particle->size = 0.0f;
}

// FUNCTION: 0x46e8a0
void particle_emitter_set_velocity(PARTICLE_EMITTER_TYPE *type, VECTOR *velocity)
{
	type->speed = vector_xyz_magnitude(velocity);
	vector_xyz_safe_normalise_given_magnitude_function(&type->direction, velocity, type->speed);
}

// FUNCTION: 0x46e8c0
void particle_emitter_set_size(PARTICLE_EMITTER_TYPE *type, unsigned int slot, float start_size, float end_size)
{
	if (slot >= type->number_of_sizes)
	{
#line 1059 "\modules5\effects\partemit.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid particle size slot specified (%d)", slot);
	}
	type->start_size[slot] = start_size;
	type->end_size[slot] = end_size;
}

// FUNCTION: 0x46e910
void particle_emitter_set_spread(PARTICLE_EMITTER_TYPE *type, float spread)
{
	type->spread = spread;
}

// FUNCTION: 0x46e920
void particle_emitter_set_rate(PARTICLE_EMITTER_TYPE *type, float rate)
{
	type->rate = rate;
}

// FUNCTION: 0x46e930
void particle_emitter_set_life(PARTICLE_EMITTER_TYPE *type, unsigned int slot, float life)
{
	if (slot >= type->number_of_lives)
	{
#line 1100 "\modules5\effects\partemit.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid particle life slot specified (%d)", slot);
	}
	type->life[slot] = life;
}

// FUNCTION: 0x46e980
void particle_emitter_set_position(PARTICLE_EMITTER_TYPE *type, VECTOR *position)
{
	VECTOR_COPY(type->position, *position);
}

// FUNCTION: 0x46e9a0
void particle_emitter_set_colour(PARTICLE_EMITTER_TYPE *type, unsigned int slot, RGB_COLOUR start_colour, RGB_COLOUR end_colour, int set_alpha)
{
	if (slot >= type->number_of_colours)
	{
#line 1127 "\modules5\effects\partemit.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Invalid particle colour slot specified (%d)", slot);
	}
	if (set_alpha)
	{
		type->start_colour[slot] = start_colour;
		type->end_colour[slot] = end_colour;
	}
	else
	{
		type->start_colour[slot].r = start_colour.r;
		type->start_colour[slot].g = start_colour.g;
		type->start_colour[slot].b = start_colour.b;
		type->end_colour[slot].r = end_colour.r;
		type->end_colour[slot].g = end_colour.g;
		type->end_colour[slot].b = end_colour.b;
	}
}

// FUNCTION: 0x46ea30
void particle_emitter_set_growth(PARTICLE_EMITTER_TYPE *type, unsigned char growth)
{
	type->animation.growth = growth;
}

// FUNCTION: 0x46ea40
PARTICLE_EMITTER *allocate_particle_emitter(void)
{
	if (first_particle_emitter)
	{
		first_particle_emitter->pred = safe_malloc_aligned_memory(particle_mem_pool, sizeof(PARTICLE_EMITTER), 0);
		memset(first_particle_emitter->pred, 0, sizeof(PARTICLE_EMITTER));
		first_particle_emitter->pred->pred = NULL;
		first_particle_emitter->pred->succ = first_particle_emitter;
		first_particle_emitter = first_particle_emitter->pred;
	}
	else
	{
		first_particle_emitter = safe_malloc_aligned_memory(particle_mem_pool, sizeof(PARTICLE_EMITTER), 0);
		memset(first_particle_emitter, 0, sizeof(PARTICLE_EMITTER));
		first_particle_emitter->pred = NULL;
		first_particle_emitter->succ = NULL;
	}
	return first_particle_emitter;
}

// FUNCTION: 0x46eae0
PARTICLE_EMITTER *get_first_particle_emitter(void)
{
	return first_particle_emitter;
}

// FUNCTION: 0x46eaf0
float particle_anim_none(float interpolant)
{
	return 0.0f;
}

// FUNCTION: 0x46eb00
float particle_anim_linear_up(float interpolant)
{
	return interpolant;
}

// FUNCTION: 0x46eb10
float particle_anim_linear_down(float interpolant)
{
	return 1.0f - interpolant;
}

// FUNCTION: 0x46eb20
float particle_anim_square_up_acc(float interpolant)
{
	return interpolant * interpolant;
}

// FUNCTION: 0x46eb30
float particle_anim_square_up_dec(float interpolant)
{
	return 1.0f - (1.0f - interpolant) * (1.0f - interpolant);
}

// FUNCTION: 0x46eb50
float particle_anim_square_down(float interpolant)
{
	return 1.0f - interpolant * interpolant;
}

// FUNCTION: 0x46eb60
float particle_anim_square_up_down_20(float interpolant)
{
	float peak = 0.2f;
	float value;

	if (interpolant <= peak)
		value = interpolant / peak - 1.0f;
	else
		value = (1.0f - interpolant) / (1.0f - peak) - 1.0f;
	return 1.0f - value * value;
}

// FUNCTION: 0x46ebb0
float particle_anim_square_up_20(float interpolant)
{
	float peak = 0.2f;
	float value;

	if (interpolant <= peak)
		value = interpolant / peak - 1.0f;
	else
		value = 0.0f;
	return 1.0f - value * value;
}

// FUNCTION: 0x46ec00
float particle_anim_sin(float interpolant)
{
	return (float)sin(interpolant * (float)PI);
}

// FUNCTION: 0x46ec20
float particle_anim_sin_hs(float interpolant)
{
	return (float)sin(interpolant * ((float)PI - 0.5f) + 0.5f);
}

// FUNCTION: 0x46ec40
float particle_anim_sin_ramp_sustain(float interpolant)
{
	float value;

	if (interpolant < 0.5f)
	{
		value = 1.0f - SQUARE(interpolant * 2.0f - 1.0f);
	}
	else
		value = 1.0f;
	return value;
}
