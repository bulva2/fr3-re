/* \modules5\effects\partsys.c: the particle system's texture slots and update hooks. Names are ours where the
   original names are unknown. */

#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <vector.h>

typedef struct TEXTURE_STRUCT TEXTURE;

typedef struct
{
	char name[0x40];
	TEXTURE *texture;
} PARTICLE_TEXTURE_SLOT;

extern char *safe_strcpy(char *dst, int size, const char *src);
extern void initialise_particle_pool(void);
extern void initialise_particle_renderer(void);
extern void deinitialise_particle_emitters(void);
extern void deinitialise_particle_renderer(void);
extern void update_all_particle_emitters(float delta_time, VECTOR *a, VECTOR *b);
extern void draw_particles(int flags);
extern void remove_all_particles(void);

MEMORY_POOL particle_mem_pool;
int random_number;
PARTICLE_TEXTURE_SLOT particle_texture_slots[32];
int number_of_particle_texture_slots = 0;
int particle_system_initialised = 0;
int particle_system_enabled = 1;
float particle_density = 1.0f;

// FUNCTION: 0x4697e0
void initialise_particle_system(void)
{
	particle_mem_pool = create_memory_pool("Particle System");
	initialise_particle_pool();
	initialise_particle_renderer();
	particle_system_initialised = 1;
}

// FUNCTION: 0x469810
void deinitialise_particle_system(void)
{
	deinitialise_particle_emitters();
	deinitialise_particle_renderer();
	particle_system_initialised = 0;
}

// FUNCTION: 0x469830
void update_particle_system(float delta_time, VECTOR *a, VECTOR *b)
{
	if (particle_system_enabled)
		update_all_particle_emitters(delta_time, a, b);
}

// FUNCTION: 0x469860
void draw_particle_system(int flags)
{
	if (particle_system_enabled)
		draw_particles(flags);
}

// FUNCTION: 0x469870
void disable_particle_system(void)
{
	particle_system_enabled = 0;
}

// FUNCTION: 0x469880
void reset_particle_system(void)
{
	remove_all_particles();
}

// FUNCTION: 0x469890
int get_particle_system_initialised(void)
{
	return particle_system_initialised;
}

// FUNCTION: 0x4698a0
void set_particle_density(float value)
{
	particle_density = value;
}

// FUNCTION: 0x4698b0
float get_particle_density(void)
{
	return particle_density;
}

// FUNCTION: 0x4698c0
int add_particle_texture_slot(char *name)
{
	int i;

	if (number_of_particle_texture_slots >= 32)
	{
#line 172 "\modules5\effects\partsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Maximum number of particle system texture slots reached");
	}
	for (i = 0; i < number_of_particle_texture_slots; i++)
	{
		if (!strcmp(particle_texture_slots[i].name, name))
			return -1;
	}
	safe_strcpy(particle_texture_slots[number_of_particle_texture_slots].name, 0x40, name);
	return number_of_particle_texture_slots++;
}

// FUNCTION: 0x469960
int get_particle_texture_slot_index(char *name)
{
	int i;

	for (i = 0; i < number_of_particle_texture_slots; i++)
	{
		if (!strcmp(particle_texture_slots[i].name, name))
			return i;
	}
	return -1;
}

// FUNCTION: 0x4699b0
PARTICLE_TEXTURE_SLOT *get_particle_texture_slot(int slot)
{
	return &particle_texture_slots[slot];
}

// FUNCTION: 0x4699d0
void set_particle_texture_slot_texture(int slot, TEXTURE *texture)
{
	particle_texture_slots[slot].texture = texture;
}

// FUNCTION: 0x4699f0
TEXTURE *get_particle_texture_slot_texture(int slot)
{
	return particle_texture_slots[slot].texture;
}

// FUNCTION: 0x469a10
int get_number_of_particle_texture_slots(void)
{
	return number_of_particle_texture_slots;
}
