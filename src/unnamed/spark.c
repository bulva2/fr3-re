/* Sparks (our file and function names; the memory pool is called "spark effect"): particles thrown up where a car touches
   something, which fall, bounce on the ground once they reach it and are drawn as streaks. Original range 0x46b8a0-0x46c315. */

#include <stddef.h>
#include <memalloc.h>
#include <safemem.h>
#include <random.h>
#include <vector.h>
#include <streak.h>

#define NUMBER_OF_SPARKS 600
#define SPARK_LIFETIME 2.0f

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)
#define RANDOM_FLOAT() (RANDOM_NUMBER() * (1.0f / 32767.0f))
#define RANDOM_SIGNED_FLOAT() ((RANDOM_NUMBER() - 0x4000) * (1.0f / 16384.0f))
#define RANDOM_RANGE(from, to) (RANDOM_FLOAT() * ((to) - (from)) + (from))

extern void func_42ce20(float angle, float *a, float *b);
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
		func_42ce20(angle, &sine, &cosine);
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
	VECTOR spark_position;
	VECTOR side_part;
	VECTOR spark_velocity;
	VECTOR forward;
	int loop;
	VECTOR forward_part;
	float side_scale;
	VECTOR origin;
	VECTOR side;
	int first;
	float strength;
	int last;
	VECTOR up;

	origin.x = position->x;
	origin.y = position->y;
	origin.z = position->z;
	origin.w = position->w;
	forward.x = velocity->x;
	forward.y = velocity->y;
	forward.z = velocity->z;
	forward.w = velocity->w;
	strength = vector_xyz_magnitude(&forward);
	forward.x = -forward.x;
	forward.y = -forward.y;
	forward.z = -forward.z;
	forward.w = -forward.w;
	vector_xyz_safe_normalise_function(&forward, &forward);
	up.x = normal->x;
	up.y = normal->y;
	up.z = normal->z;
	up.w = normal->w;
	vector_xyz_cross_product_function(&side, &forward, &up);
	vector_xyz_cross_product_function(&up, &forward, &side);
	strength = MAX(0.0f, strength - 15.0f);
	strength = MIN(30.0f, strength);
	last = sparks->last_new_particle;
	first = sparks->first_new_particle;
	for (loop = first; loop < last; loop++)
	{
		float up_scale;
		STREAK_PARTICLE *spark = &sparks->particles[loop];
		VECTOR offset;
		int active;
		VECTOR up_part;
		float forward_scale;

		forward_scale = RANDOM_RANGE(1.2f, 2.2f);
		side_scale = RANDOM_FLOAT() * 0.4f - 0.2f;
		up_scale = 0.2f - RANDOM_FLOAT() * 0.8f;
		if (RANDOM_FLOAT() < 0.09f)
			up_scale = -1.0f - RANDOM_FLOAT() * 0.4f;
		forward_part.x = forward.x * forward_scale;
		forward_part.y = forward.y * forward_scale;
		forward_part.z = forward.z * forward_scale;
		forward_part.w = forward.w * forward_scale;
		up_part.x = up.x * up_scale;
		up_part.y = up.y * up_scale;
		up_part.z = up.z * up_scale;
		up_part.w = up.w * up_scale;
		spark_velocity.x = forward_part.x + up_part.x;
		spark_velocity.y = forward_part.y + up_part.y;
		spark_velocity.z = forward_part.z + up_part.z;
		spark_velocity.w = forward_part.w + up_part.w;
		side_part.x = side.x * side_scale;
		side_part.y = side.y * side_scale;
		side_part.z = side.z * side_scale;
		side_part.w = side.w * side_scale;
		offset.x = RANDOM_FLOAT() * 0.1f * up_part.x;
		offset.y = RANDOM_FLOAT() * 0.1f * up_part.y;
		offset.z = RANDOM_FLOAT() * 0.1f * up_part.z;
		offset.w = RANDOM_FLOAT() * 0.1f * up_part.w;
		spark_velocity.x += side_part.x;
		spark_velocity.y += side_part.y;
		spark_velocity.z += side_part.z;
		spark_velocity.w += side_part.w;
		spark_velocity.x *= strength * 0.03f;
		spark_velocity.y *= strength * 0.03f;
		spark_velocity.z *= strength * 0.03f;
		spark_velocity.w *= strength * 0.03f;
		spark_position.x = origin.x;
		spark_position.y = origin.y;
		spark_position.z = origin.z;
		spark_position.w = origin.w;
		spark_position.x += offset.x;
		spark_position.y += offset.y;
		spark_position.z += offset.z;
		spark_position.w += offset.w;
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
