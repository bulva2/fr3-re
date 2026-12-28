/* \fr3\source\game\gamepool.c: setting up the memory pools, and the 3D objects and graphics made in them. The pools' numbers are in
   gamepool.h. Header name is ours. */
#ifndef GAMEOBJ_H
#define GAMEOBJ_H

#include <inst3d.h>
#include <texgraph.h>

extern void initialise_game_memory_pools(void);
extern void deinitialise_game_memory_pools(void);
extern TEXTURE_GRAPHIC *create_game_texture_graphic_from_collection(int pool, TEXTURE_GRAPHIC_COLLECTION *collection, char *filename);
extern OBJECT_3D_INSTANCE *construct_game_3d_object(int pool, object_3d_id_number id);
extern void destruct_game_3d_object(int pool, OBJECT_3D_INSTANCE *instance);

#endif
