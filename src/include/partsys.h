/* \modules5\effects\partsys.c: the particle system. Header name is ours; names are FR2's where it has them. */
#ifndef PARTSYS_H
#define PARTSYS_H

#include <memalloc.h>

extern MEMORY_POOL particle_mem_pool;
extern int random_number;		/* seed of the particle effects' random numbers */
extern int get_particle_texture_slot_index(char *name);

#endif
