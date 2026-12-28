/* \modules5\3d\3dconstr.c: builds the instances of 3d objects and looks up the lights, cameras and locators of a scene. Header name is
   ours. */
#ifndef _3DCONSTR_H
#define _3DCONSTR_H

#include <3dobjdb.h>
#include <inst3d.h>
#include <memalloc.h>
#include <vector.h>

extern void set_minimum_scene_approximation_number(int number);
extern void set_scene_approximation_number_adjustment(int number);
extern int get_scene_approximation_number(OBJECT_3D_SCENE_DATABASE_ENTRY *scene, float distance);
extern OBJECT_3D_INSTANCE *construct_3d_object(MEMORY_POOL pool, object_3d_id_number scene_id);
extern OBJECT_3D_INSTANCE *construct_3d_object_using_memory(object_3d_id_number scene_id, char *memory, int *memory_size_used);
extern void destruct_3d_object(MEMORY_POOL pool, OBJECT_3D_INSTANCE *object);
extern void set_object_3d_livery_id(OBJECT_3D_INSTANCE *object, object_3d_id_number livery_id);
extern OBJECT_3D_SCENE_LIGHT *get_3d_scene_light(object_3d_id_number scene_id, unsigned int light_id, int light_depth);
extern char *get_3d_scene_camera_name(OBJECT_3D_SCENE_CAMERA *camera, object_3d_id_number scene_id);
extern int get_3d_scene_cameras_covering_point(object_3d_id_number scene_id, unsigned int camera_id, VECTOR *point,
	OBJECT_3D_SCENE_CAMERA **array, int array_size);
extern int point_is_in_coverage_mesh(VECTOR *point, OBJECT_3D_COVERAGE_MESH *mesh);
extern float get_object_3d_maximum_lod_distance(object_3d_id_number scene_id);
extern int get_object_3d_locators_in_scene(OBJECT_3D_SCENE_LOCATOR **locators, int maximum_number_of_locators,
	object_3d_id_number scene_id, unsigned int locator_id);

#endif
