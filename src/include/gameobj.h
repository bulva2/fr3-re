/* \fr3\source\game\gamepool.c: setting up the memory pools, and the 3D objects and graphics made in them. The pools' numbers are in
   gamepool.h. Header name is ours. */
#ifndef GAMEOBJ_H
#define GAMEOBJ_H

extern void initialise_game_memory_pools(void);
extern void deinitialise_game_memory_pools(void);
extern int create_game_texture_graphic_from_collection(int pool, void *a, void *b);
extern int construct_game_3d_object(int pool, void *a);
extern int destruct_game_3d_object(int pool, void *a, void *b, void *c);

#endif
