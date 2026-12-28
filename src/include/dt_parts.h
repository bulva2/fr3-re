/* A director's cameras and viewports: loading and creating them, and changing between them. Header name is ours. */
#ifndef DT_PARTS_H
#define DT_PARTS_H

#include <entity.h>
#include <file_tag.h>

struct CAMERA_DATA_STRUCT;

extern void load_director_cameras(ENTITY *director, char *filename);
extern void load_director_viewports(ENTITY *director, char *filename);
extern ENTITY *load_camera(TAG_MEMORY_FILE *file_ptr, ENTITY *director);
extern ENTITY *change_to_subject_transition_camera(ENTITY *director);
extern void create_director_object_cameras(ENTITY *director, int object, int sub_type, int data_ac);
extern int check_interpolant_between_interpolant_pair(ENTITY *camera, float interpolant, float *distance);
extern ENTITY *create_director_camera_entity(ENTITY *director, struct CAMERA_DATA_STRUCT *camera_data, int sub_type, int data_ac,
	int data_c0, int data_c4, int data_bc);

#endif
