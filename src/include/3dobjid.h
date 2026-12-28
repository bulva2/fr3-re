/* \modules5\3d\3dobjid.c: finds the things in a 3d object database by name or id, and lists the textures an instance uses. Header name
   is ours. */
#ifndef _3DOBJID_H
#define _3DOBJID_H

#include <3dobjdb.h>
#include <3dobjvis.h>
#include <inst3d.h>
#include <memalloc.h>
#include <obj3d.h>

extern char *initialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db, char *file_mem);
extern void deinitialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE_INFO *db);
extern int validate_object_3d_id_number(object_3d_id_number id);
extern char *get_object_3d_name_from_id(object_3d_id_number id);
extern int get_object_3d_number_of_scene_links(object_3d_id_number scene_id);
extern void *get_object_3d_scene_links(object_3d_id_number scene_id);
extern object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number database_id, char *name);
extern char *get_object_3d_texture_name_from_texture_ptr(TEXTURE *texture);
extern object_3d_id_number get_object_3d_texture_id_from_texture_ptr(TEXTURE *texture);
extern object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number database_id, char *name);
extern int get_object_3d_scene_references_livery_id(object_3d_id_number scene_id, object_3d_id_number livery_id);
extern object_3d_id_number get_object_3d_texture_transform_id_from_name(object_3d_id_number database_id, char *name);
extern char *get_object_3d_texture_transform_name_from_id(object_3d_id_number id);
extern object_3d_id_number get_object_3d_scene_link_type_id_from_name(object_3d_id_number database_id, char *name);
extern char *get_object_3d_camera_name_from_id(object_3d_id_number camera_id);
extern object_3d_id_number get_object_3d_light_id_from_name(object_3d_id_number database_id, char *name);
extern object_3d_id_number get_object_3d_locator_id_from_name(object_3d_id_number database_id, char *name);
extern object_3d_id_number get_object_3d_shadow_geometry_id_from_scene_id(object_3d_id_number scene_id);
extern object_3d_id_number get_object_3d_boundary_type_id_from_name(object_3d_id_number database_id, char *name);
extern int get_object_3d_number_of_texture_transformations(object_3d_id_number scene_id);
extern void *get_object_3d_texture_transformation_ids(object_3d_id_number scene_id);
extern void set_object_3d_texture_livery(OBJECT_3D_INSTANCE *object);
extern OBJECT_3D_BOUNDS *get_object_3d_collision_bounds(object_3d_id_number scene_id);
extern OBJECT_3D_BOUNDS *get_object_3d_shadow_bounds(object_3d_id_number scene_id);
extern int get_object_3d_number_of_boundary_lines(object_3d_id_number scene_id);
extern void *get_object_3d_boundary_lines(object_3d_id_number scene_id);
extern void set_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj);
extern void destroy_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj);
extern TEXTURE **get_object_3d_opaque_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures);
extern TEXTURE **get_object_3d_translucent_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures);
extern TEXTURE **get_object_3d_shadow_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures);

#endif
