/* \modules5\effects\partsys.c: the particle system. Header name is ours; names are FR2's where it has them. */
#ifndef PARTSYS_H
#define PARTSYS_H

#include <memalloc.h>
#include <obj3d.h>
#include <vector.h>

extern MEMORY_POOL particle_mem_pool;
extern int random_number;		/* seed of the particle effects' random numbers */
extern int get_particle_texture_slot_index(char *name);

extern void initialise_particle_system(void);
extern void deinitialise_particle_system(void);
extern void update_particle_system(float delta_time, VECTOR *a, VECTOR *b);
extern void draw_particle_system(int flags);
extern void disable_particle_system(void);
extern void reset_particle_system(void);
extern int get_particle_system_initialised(void);
extern void set_particle_density(float value);
extern int add_particle_texture_slot(char *name);
extern void set_particle_texture_slot_texture(int slot, TEXTURE *texture);
extern TEXTURE *get_particle_texture_slot_texture(int slot);

#endif
