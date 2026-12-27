/* The 3D object databases (0x438680-0x43d7b0, not decompiled yet). An id packs the kind of thing, the database and the thing's
   index; a part of it with all bits set means it isn't valid. Header name is ours. */
#ifndef OBJ3D_H
#define OBJ3D_H

#include <memalloc.h>

typedef int object_3d_id_number;

#define INVALID_OBJECT_3D_ID -1
#define OBJECT_3D_ID_VALID(id) (((id) & 0xff) != 0xff && ((id) & 0xf00) != 0xf00 && ((id) & 0xf000) != 0xf000 && \
	((id) & 0xffff0000) != 0xffff0000)

/* known members only */
typedef struct
{
	char unknown_0[11];
	unsigned char field_b_0 : 1;
	unsigned char field_b_1 : 1;
	unsigned char field_b_2 : 1;
	unsigned char field_b_3 : 2;
	unsigned char field_b_5 : 2;
	unsigned char field_b_7 : 1;
} TEXTURE;

extern object_3d_id_number load_object_3d_database(MEMORY_POOL pool, char *filename);		/* load a database */
extern void unload_object_3d_database(MEMORY_POOL pool, object_3d_id_number id, int flags);		/* unload one */
extern object_3d_id_number get_object_3d_id_from_name(object_3d_id_number id, char *name);			/* an object's id from its name */
extern object_3d_id_number get_object_3d_texture_id_from_name(object_3d_id_number id, char *name);			/* a texture's id from its name */
extern TEXTURE *get_object_3d_texture_ptr_from_id(object_3d_id_number id);								/* a texture from its id */
extern TEXTURE *get_object_3d_texture_from_name(object_3d_id_number id, char *name);					/* a texture from its name */
extern void func_443550(int x);

#endif
