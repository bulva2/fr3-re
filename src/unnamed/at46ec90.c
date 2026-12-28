/* Original file unknown: a pool of 1500 particles. */

#include <string.h>
#include <safemem.h>
#include <partemit.h>
#include <partsys.h>

#define NUMBER_OF_PARTICLES 1500

PARTICLE *particle_pool = NULL;
int number_of_free_particles;
PARTICLE *free_particles;

// FUNCTION: 0x46ec90
void initialise_particle_pool(void)
{
	PARTICLE *particle;
	int i;

	free_particles = 0;
	number_of_free_particles = 0;
	particle_pool = safe_malloc_aligned_memory(particle_mem_pool, NUMBER_OF_PARTICLES * sizeof(PARTICLE), 0);

	for (i = 0; i < NUMBER_OF_PARTICLES; i++)
	{
		memset(&particle_pool[i], 0, sizeof(PARTICLE));
		particle = &particle_pool[i];
		particle->succ = free_particles;
		free_particles = particle;
		number_of_free_particles++;
	}

	do
		particle = particle->succ;
	while (particle);

	initialise_particle_emitters();
}

// FUNCTION: 0x46ed10
PARTICLE *allocate_particle(PARTICLE_EMITTER *emitter, PARTICLE_TYPE type)
{
	PARTICLE *particle;

	if (!free_particles)
		return 0;
	particle = free_particles;
	free_particles = particle->succ;
	particle->succ = 0;
	particle->succ = emitter->particles;
	emitter->particles = particle;
	number_of_free_particles--;
	return particle;
}

// FUNCTION: 0x46ed50
void free_particle(PARTICLE *particle)
{
	particle->succ = free_particles;
	free_particles = particle;
	number_of_free_particles++;
}

// FUNCTION: 0x46ed70
int get_number_of_free_particles(void)
{
	return number_of_free_particles;
}

// FUNCTION: 0x46ed80
int get_number_of_used_particles(void)
{
	return NUMBER_OF_PARTICLES - number_of_free_particles;
}
