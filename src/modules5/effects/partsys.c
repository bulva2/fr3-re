/* \modules5\effects\partsys.c: the particle system's texture slots and update hooks. Names are ours where the
   original names are unknown. */

#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <vector.h>

typedef struct TEXTURE TEXTURE;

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
PARTICLE_TEXTURE_SLOT data_8989f0[32];
int data_58feb8 = 0;
int data_58febc = 0;
int data_58fec0 = 1;
float data_58fec4 = 1.0f;

// FUNCTION: 0x4697e0
void initialise_particle_system(void)
{
	particle_mem_pool = create_memory_pool("Particle System");
	initialise_particle_pool();
	initialise_particle_renderer();
	data_58febc = 1;
}

// FUNCTION: 0x469810
void deinitialise_particle_system(void)
{
	deinitialise_particle_emitters();
	deinitialise_particle_renderer();
	data_58febc = 0;
}

// FUNCTION: 0x469830
void update_particle_system(float delta_time, VECTOR *a, VECTOR *b)
{
	if (data_58fec0)
		update_all_particle_emitters(delta_time, a, b);
}

// FUNCTION: 0x469860
void draw_particle_system(int flags)
{
	if (data_58fec0)
		draw_particles(flags);
}

// FUNCTION: 0x469870
void disable_particle_system(void)
{
	data_58fec0 = 0;
}

// FUNCTION: 0x469880
void reset_particle_system(void)
{
	remove_all_particles();
}

// FUNCTION: 0x469890
int get_particle_system_initialised(void)
{
	return data_58febc;
}

// FUNCTION: 0x4698a0
void set_particle_density(float value)
{
	data_58fec4 = value;
}

// FUNCTION: 0x4698b0
float get_particle_density(void)
{
	return data_58fec4;
}

// FUNCTION: 0x4698c0
int add_particle_texture_slot(char *name)
{
	int i;

	if (data_58feb8 >= 32)
	{
#line 172 "\modules5\effects\partsys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Maximum number of particle system texture slots reached");
	}
	for (i = 0; i < data_58feb8; i++)
	{
		if (!strcmp(data_8989f0[i].name, name))
			return -1;
	}
	safe_strcpy(data_8989f0[data_58feb8].name, 0x40, name);
	return data_58feb8++;
}

// FUNCTION: 0x469960
int get_particle_texture_slot_index(char *name)
{
	int i;

	for (i = 0; i < data_58feb8; i++)
	{
		if (!strcmp(data_8989f0[i].name, name))
			return i;
	}
	return -1;
}

// FUNCTION: 0x4699b0
PARTICLE_TEXTURE_SLOT *get_particle_texture_slot(int slot)
{
	return &data_8989f0[slot];
}

// FUNCTION: 0x4699d0
void set_particle_texture_slot_texture(int slot, TEXTURE *texture)
{
	data_8989f0[slot].texture = texture;
}

// FUNCTION: 0x4699f0
TEXTURE *get_particle_texture_slot_texture(int slot)
{
	return data_8989f0[slot].texture;
}

// FUNCTION: 0x469a10
int get_number_of_particle_texture_slots(void)
{
	return data_58feb8;
}
