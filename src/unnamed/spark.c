/* Sparks (our file and function names; the memory pool is called "spark effect"): particles thrown up where a car touches
   something, which fall, bounce on the ground once they reach it and are drawn as streaks. Original range 0x46b8a0-0x46c315. */

#include <stddef.h>
#include <memalloc.h>
#include <safemem.h>
#include <random.h>
#include <vector.h>
#include <streak.h>
#include <matrix.h>

#define NUMBER_OF_SPARKS 600
#define SPARK_LIFETIME 2.0f

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* RANDOM_FLOAT() as a scale gives every component its own random number */
#define VECTOR_COPY(a, b) ((a).x = (b).x, (a).y = (b).y, (a).z = (b).z, (a).w = (b).w)
#define VECTOR_NEGATE(a, b) ((a).x = -(b).x, (a).y = -(b).y, (a).z = -(b).z, (a).w = -(b).w)
#define VECTOR_ADD(a, b, c) ((a).x = (b).x + (c).x, (a).y = (b).y + (c).y, (a).z = (b).z + (c).z, (a).w = (b).w + (c).w)
#define VECTOR_SCALE(a, b, s) ((a).x = (b).x * (s), (a).y = (b).y * (s), (a).z = (b).z * (s), (a).w = (b).w * (s))
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)
#define RANDOM_FLOAT() (RANDOM_NUMBER() * (1.0f / 32767.0f))
#define RANDOM_SIGNED_FLOAT() ((RANDOM_NUMBER() - 0x4000) * (1.0f / 16384.0f))
#define RANDOM_RANGE(from, to) (RANDOM_FLOAT() * ((to) - (from)) + (from))

extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

void reset_sparks(void);

int sparks_initialised = 0;
MEMORY_POOL spark_memory_pool = NO_MEMORY_POOL;
void *spark_texture = NULL;
STREAK_SYSTEM *sparks = NULL;
STREAK_SYSTEM spark_system;

// FUNCTION: 0x46b8a0
void set_spark_texture(void *texture)
{
	spark_texture = texture;
	sparks->texture = texture;
}

// FUNCTION: 0x46b8c0
void initialise_sparks(void)
{
	spark_memory_pool = create_memory_pool("spark effect");
	sparks = &spark_system;
	sparks->particles = safe_malloc_aligned_memory(spark_memory_pool, NUMBER_OF_SPARKS * sizeof(STREAK_PARTICLE), 0);
	sparks_initialised = 1;
	initialise_streak_renderer();
	reset_sparks();
}

// FUNCTION: 0x46b910
void deinitialise_sparks(void)
{
	deinitialise_streak_renderer();
	safe_free(spark_memory_pool, sparks->particles);
	sparks_initialised = 0;
}

// FUNCTION: 0x46b940
void reset_sparks(void)
{
	float angle;
	int loop;
	float speed;
	float radius;

	sparks->number_of_particles = NUMBER_OF_SPARKS;
	sparks->texture = NULL;
	sparks->unknown_4 = 0;
	sparks->new_particles = 0.0f;
	sparks->first_new_particle = 0;
	sparks->last_new_particle = 0;
	for (loop = 0; loop < NUMBER_OF_SPARKS; loop++)
	{
		float sine;
		float cosine;
		VECTOR velocity;
		VECTOR position;
		float height;

		angle = RANDOM_FLOAT() * 6.2831853f;
		radius = RANDOM_FLOAT() * 50.0f + 0.5f;
		height = RANDOM_FLOAT() + 0.3f;
		height *= 9.0f;
		get_sin_cos_pair(angle, &sine, &cosine);
		position.x = radius * sine;
		position.y = height;
		position.z = radius * cosine;
		position.w = 0.0f;
		speed = 2.5f;
		velocity.x = RANDOM_SIGNED_FLOAT() * speed;
		velocity.y = -(5.0f + RANDOM_FLOAT() * 5.0f);
		velocity.z = RANDOM_SIGNED_FLOAT() * speed;
		velocity.w = 0.0f;
		sparks->particles[loop].active = 0;
		sparks->particles[loop].ground_y = 0.0f;
		sparks->particles[loop].position = position;
		sparks->particles[loop].stretch = position;
		sparks->particles[loop].velocity = velocity;
		sparks->particles[loop].age = 0.0f;
		sparks->particles[loop].brightness = RANDOM_FLOAT() * 0.35f + 0.6f;
	}
}

// FUNCTION: 0x46bb80
void set_spark_density(float density)
{
	sparks->number_of_particles = density * 600.0f;
}

// FUNCTION: 0x46bbb0
void update_sparks(float delta_time)
{
	VECTOR movement;
	float gravity;
	int loop;
	float distance;

	sparks->new_particles += delta_time * 55.0f;
	while (sparks->new_particles > 1.0f)
	{
		sparks->new_particles -= 1.0f;
		sparks->last_new_particle++;
	}
	if (sparks->last_new_particle > NUMBER_OF_SPARKS)
	{
		sparks->first_new_particle = 0;
		sparks->last_new_particle = 0;
	}
	distance = delta_time * 13.0f;
	gravity = delta_time * 3.0f;
	for (loop = 0; loop < NUMBER_OF_SPARKS; loop++)
	{
		STREAK_PARTICLE *spark = &sparks->particles[loop];

		if (spark->active)
		{
			float time;
			float velocity_y;

			velocity_y = spark->velocity.y;
			velocity_y -= gravity;
			spark->velocity.y = velocity_y;
			spark->stretch.y = velocity_y - gravity;
			if (spark->position.y < spark->ground_y)
			{
				velocity_y *= -0.5;
				spark->velocity.y = velocity_y;
				spark->position.y = spark->ground_y;
				spark->stretch.y = velocity_y * -0.5f;
			}
			time = SPARK_LIFETIME - spark->age;
			movement.x = spark->velocity.x * distance;
			movement.y = spark->velocity.y * distance;
			movement.z = spark->velocity.z * distance;
			movement.w = spark->velocity.w * distance;
			spark->position.x += movement.x;
			spark->position.y += movement.y;
			spark->position.z += movement.z;
			spark->position.w += movement.w;
			spark->stretch.x = spark->velocity.x * (time * time * time * time * 0.1f);
			spark->stretch.y = spark->velocity.y * (time * time * time * time * 0.1f);
			spark->stretch.z = spark->velocity.z * (time * time * time * time * 0.1f);
			spark->stretch.w = spark->velocity.w * (time * time * time * time * 0.1f);
			spark->age += delta_time;
			if (spark->age > SPARK_LIFETIME)
				spark->active = 0;
		}
	}
}

// FUNCTION: 0x46bd90
void add_sparks(VECTOR *position, VECTOR *normal, VECTOR *velocity, VECTOR *ground, float unused)
{
	VECTOR origin;
	float side_scale;
	int loop;
	int first;
	VECTOR spark_velocity;
	float strength;
	VECTOR spark_position;
	VECTOR forward;
	float up_scale;
	VECTOR side;
	STREAK_PARTICLE *spark;
	VECTOR up;
	VECTOR forward_part;
	int last;
	VECTOR side_part;
	float forward_scale;
	VECTOR up_part;
	VECTOR offset;

	VECTOR_COPY(origin, *position);
	VECTOR_COPY(forward, *velocity);
	strength = vector_xyz_magnitude(&forward);
	VECTOR_NEGATE(forward, forward);
	vector_xyz_safe_normalise_function(&forward, &forward);
	VECTOR_COPY(up, *normal);
	vector_xyz_cross_product_function(&side, &forward, &up);
	vector_xyz_cross_product_function(&up, &forward, &side);
	strength = MAX(0.0f, strength - 15.0f);
	strength = MIN(30.0f, strength);
	last = sparks->last_new_particle;
	first = sparks->first_new_particle;
	for (loop = first; loop < last; loop++)
	{
		spark = &sparks->particles[loop];
		forward_scale = RANDOM_RANGE(1.2f, 2.2f);
		side_scale = RANDOM_FLOAT() * 0.4f - 0.2f;
		up_scale = 0.2f - RANDOM_FLOAT() * 0.8f;
		if (RANDOM_FLOAT() < 0.09f)
			up_scale = -1.0f - RANDOM_FLOAT() * 0.4f;
		VECTOR_SCALE(forward_part, forward, forward_scale);
		VECTOR_SCALE(up_part, up, up_scale);
		VECTOR_SCALE(side_part, side, side_scale);
		VECTOR_SCALE(offset, up_part, RANDOM_FLOAT() * 0.1f);
		VECTOR_ADD(spark_velocity, forward_part, up_part);
		VECTOR_ADD(spark_velocity, spark_velocity, side_part);
		VECTOR_SCALE(spark_velocity, spark_velocity, strength * 0.03f);
		VECTOR_ADD(spark_position, origin, offset);
		spark->ground_y = ground->y;
		spark->position = spark_position;
		spark->stretch = spark_velocity;
		spark->velocity = spark_velocity;
		spark->age = 0.0f;
		spark->active = strength > 5.0f;
	}
	sparks->first_new_particle = sparks->last_new_particle;
}
// FUNCTION: 0x46c300
void draw_sparks(void)
{
	draw_streaks(sparks);
}

// FUNCTION: 0x46c310
void *get_spark_texture(void)
{
	return spark_texture;
}
