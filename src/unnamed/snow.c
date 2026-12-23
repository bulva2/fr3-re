/* Snow (our file name; the memory pool is called "Snow effect"): snowflakes around each player's camera, which fall to the
   ground and start again above it. Original range 0x46b060-0x46b895. */

#include <stddef.h>
#include <app3d.h>
#include <memalloc.h>
#include <safemem.h>
#include <random.h>
#include <vector.h>
#include <matrix.h>

#define MAX_SNOW_SYSTEMS 4
#define NUMBER_OF_SNOWFLAKES 600
#define PI 3.14159265f

#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)
#define RANDOM_FLOAT() (RANDOM_NUMBER() * (1.0f / 32767.0f))
#define RANDOM_SIGNED_FLOAT() ((RANDOM_NUMBER() - 0x4000) * (1.0f / 16384.0f))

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

void initialise_snow_particles(void);

int snow_initialised = 0;
MEMORY_POOL snow_memory_pool = NO_MEMORY_POOL;
void *snow_texture = NULL;
int number_of_snow_systems = 0;
SNOW_SYSTEM *snow_systems[MAX_SNOW_SYSTEMS];

// FUNCTION: 0x46b060
void set_snow_texture(void *texture)
{
	int loop;

	snow_texture = texture;
	for (loop = 0; loop < number_of_snow_systems; loop++)
		snow_systems[loop]->texture = texture;
}

// FUNCTION: 0x46b0a0
void initialise_snow(int number)
{
	int loop;

	snow_memory_pool = create_memory_pool("Snow effect");
	number_of_snow_systems = number;
	for (loop = 0; loop < number_of_snow_systems; loop++)
	{
		snow_systems[loop] = safe_malloc_aligned_memory(snow_memory_pool, sizeof(SNOW_SYSTEM), 0);
		snow_systems[loop]->particles = safe_malloc_aligned_memory(snow_memory_pool, NUMBER_OF_SNOWFLAKES * sizeof(SNOW_PARTICLE), 128);
	}
	snow_initialised = 1;
	initialise_snow_renderer();
	initialise_snow_particles();
}

// FUNCTION: 0x46b120
void deinitialise_snow(void)
{
	int loop;

	deinitialise_snow_renderer();
	for (loop = 0; loop < number_of_snow_systems; loop++)
	{
		safe_free(snow_memory_pool, snow_systems[loop]->particles);
		safe_free(snow_memory_pool, snow_systems[loop]);
	}
	snow_initialised = 0;
}

// FUNCTION: 0x46b180
void initialise_snow_particles(void)
{
	int system;
	int loop;
	float angle;
	float radius;
	VECTOR position;
	VECTOR velocity;
	float height;
	float sine;
	float cosine;

	for (system = 0; system < number_of_snow_systems; system++)
	{
		snow_systems[system]->number_of_particles = 0;
		snow_systems[system]->texture = NULL;
		snow_systems[system]->data_14 = 0;
		snow_systems[system]->velocity.x = 0.0f;
		snow_systems[system]->velocity.y = 0.0f;
		snow_systems[system]->velocity.z = 0.0f;
		snow_systems[system]->velocity.w = 0.0f;
		snow_systems[system]->position.x = 0.0f;
		snow_systems[system]->position.y = 0.0f;
		snow_systems[system]->position.z = 0.0f;
		snow_systems[system]->position.w = 0.0f;
		for (loop = 0; loop < NUMBER_OF_SNOWFLAKES; loop++)
		{
			angle = RANDOM_FLOAT() * (2.0f * PI);
			radius = RANDOM_FLOAT() * 50.0f + 0.5f;
			height = (RANDOM_FLOAT() + 0.3f) * 9.0f;
			get_sin_cos_pair(angle, &sine, &cosine);
			position.x = radius * sine;
			position.y = height;
			position.z = radius * cosine;
			position.w = 0.0f;
			velocity.x = RANDOM_SIGNED_FLOAT() * 2.5f;
			velocity.y = -(RANDOM_FLOAT() * 5.0f + 5.0f);
			velocity.z = RANDOM_SIGNED_FLOAT() * 2.5f;
			velocity.w = 0.0f;
			snow_systems[system]->particles[loop].ground_height = 0.0f;
			snow_systems[system]->particles[loop].position = position;
			snow_systems[system]->particles[loop].velocity = velocity;
			snow_systems[system]->particles[loop].age = 0.0f;
			snow_systems[system]->particles[loop].size = RANDOM_FLOAT() * 0.35f + 0.6f;
		}
	}
}

// FUNCTION: 0x46b490
void set_snow_density(float density)
{
	int loop;
	int number = (int)(density * (float)NUMBER_OF_SNOWFLAKES);

	for (loop = 0; loop < number_of_snow_systems; loop++)
		snow_systems[loop]->number_of_particles = number;
}

// FUNCTION: 0x46b4e0
void update_snow(int number_of_players, VECTOR **positions, float delta_time)
{
	float ground_height;
	VECTOR velocity;
	float height;
	int player;

	for (player = 0; player < number_of_players; player++)
	{
		SNOW_SYSTEM *snow = snow_systems[player];

		if (snow->number_of_particles > 0 && positions[player])
		{
			float angle;
			float s;
			float c;
			int loop;

			velocity.x = (positions[player]->x - snow->position.x) * 45.0f;
			velocity.y = (positions[player]->y - snow->position.y) * 45.0f;
			velocity.y = velocity.y * 0.15f;
			velocity.z = (positions[player]->z - snow->position.z) * 45.0f;
			velocity.w = (positions[player]->w - snow->position.w) * 45.0f;
			snow->velocity.x = velocity.x;
			snow->velocity.y = velocity.y;
			snow->velocity.z = velocity.z;
			snow->velocity.w = velocity.w;
			snow->position.x = positions[player]->x;
			snow->position.y = positions[player]->y;
			snow->position.z = positions[player]->z;
			snow->position.w = positions[player]->w;
			if (velocity.y < 0.0f)
				ground_height = positions[player]->y - 3.0f + velocity.y * delta_time * 50.0f * 32.0f;
			else
				ground_height = positions[player]->y;
			for (loop = 0; loop < snow->number_of_particles; loop++)
			{
				SNOW_PARTICLE *particle = snow->particles + loop;
				VECTOR movement;
				float radius;
				float y;

				movement.x = particle->velocity.x * delta_time;
				movement.y = particle->velocity.y * delta_time;
				movement.z = particle->velocity.z * delta_time;
				movement.w = particle->velocity.w * delta_time;
				particle->position.x += movement.x;
				particle->position.y += movement.y;
				particle->position.z += movement.z;
				particle->position.w += movement.w;
				particle->age += delta_time;
				*(int *)&y = *(int *)&particle->position.y;
				if (y < particle->ground_height)
				{
					VECTOR drift;
					VECTOR position;

					angle = RANDOM_FLOAT() * (2.0f * PI);
					get_sin_cos_pair(angle, &s, &c);
					radius = RANDOM_FLOAT() * 50.0f + 0.2f;
					height = (RANDOM_FLOAT() + 0.3f) * 9.0f;
					position.x = radius * s;
					position.y = height;
					position.z = radius * c;
					position.w = 0.0f;
					drift.x = RANDOM_SIGNED_FLOAT() * 2.1f;
					drift.y = -(RANDOM_FLOAT() * 8.5f + 7.5f);
					drift.z = RANDOM_SIGNED_FLOAT() * 2.1f;
					drift.w = 0.0f;
					drift.w = 0.0f;
					position.x += snow->position.x;
					position.y += snow->position.y;
					position.z += snow->position.z;
					position.w += snow->position.w;
					position.x += snow->velocity.x;
					position.y += snow->velocity.y;
					position.z += snow->velocity.z;
					position.w += snow->velocity.w;
					particle->position.x = position.x;
					particle->position.y = position.y;
					particle->position.z = position.z;
					particle->position.w = position.w;
					particle->velocity.x = drift.x;
					particle->velocity.y = drift.y;
					particle->velocity.z = drift.z;
					particle->velocity.w = drift.w;
					if (particle != 0)
					{
						particle->ground_height = ground_height;
						particle->age = 0.0f;
					}
				}
			}
		}
	}
}

// FUNCTION: 0x46b870
void draw_player_snow(int player)
{
	SNOW_SYSTEM *snow = snow_systems[player];

	if (snow->number_of_particles > 0)
		draw_snow(snow);
}

// FUNCTION: 0x46b890
void *get_snow_texture(void)
{
	return snow_texture;
}
