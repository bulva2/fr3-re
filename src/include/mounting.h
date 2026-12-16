/* The mountings of cameras. Header name is ours; the function names follow FR2's pattern. */
#ifndef MOUNTING_H
#define MOUNTING_H

#include <ent_data.h>
#include <file_tag.h>

/* mo_creat.c */
extern ENTITY *create_mounting_entity(ENTITY *camera, int sub_type);
extern CAMERA_SHAKE *create_mounting_shake(ENTITY *en);

/* mo_load.c */
extern ENTITY *load_mounting(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);

#endif
