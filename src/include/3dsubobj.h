/* \modules5\3d\3dsubobj.c: finds a part of an object by its name's id. Header name is ours. */
#ifndef _3DSUBOBJ_H
#define _3DSUBOBJ_H

#include <inst3d.h>
#include <3dobjdb.h>

/* A part of an instance without a name: the start of an OBJECT_3D_SUB_INSTANCE (inst3d.h). */
typedef struct
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int requires_immediate_render : 1;
	unsigned int has_shadow : 1;
	unsigned int internal_lighting : 1;
	unsigned int billboard : 1;
	int unread_c;
} OBJECT_3D_UNNAMED_SUB_INSTANCE;

typedef struct
{
	OBJECT_3D_INSTANCE *search_object;
	OBJECT_3D_SUB_INSTANCE *result_sub_object;
	int search_depth;
	object_3d_id_number sub_object_id;
	struct OBJECT_3D_DATABASE_ENTRY *object_scene;
	float relative_heading_initial;
	float relative_pitch_initial;
	float relative_roll_initial;
} OBJECT_3D_SUB_OBJECT_SEARCH_DATA;

typedef enum
{
	SUB_OBJECT_SEARCH_RESULT_INVALID,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_FOUND,
	SUB_OBJECT_SEARCH_RESULT_OBJECT_NOT_PRESENT
} SUB_OBJECT_SEARCH_RESULT_TYPES;

extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);
extern SUB_OBJECT_SEARCH_RESULT_TYPES find_object_3d_sub_object_from_sub_object(OBJECT_3D_SUB_OBJECT_SEARCH_DATA *parent_search,
	OBJECT_3D_SUB_OBJECT_SEARCH_DATA *search);

extern void initialise_scene_bounding_sub_objects(object_3d_id_number scene_id);
extern void reset_sub_object_search_statistics(void);
extern void report_sub_object_search_statistics(void);

#endif
