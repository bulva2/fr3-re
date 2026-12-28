/* mo_init.c: setting up the mountings of cameras, and freeing what the set-up allocated. Header name is ours. */
#ifndef MO_INIT_H
#define MO_INIT_H

#include <entity.h>

extern void initialise_mounting_entity(ENTITY *en, int sub_type);
extern void initialise_mounting_shake(ENTITY *en);
extern void deinitialise_mounting_entity(ENTITY *en);
extern void reinitialise_mounting_entity(ENTITY *en);

#endif
