/* \modules5\3d\pc\3dobject.c: the state of the object being drawn: its surface, textures, colours, lights and
   matrices. Header name is ours. */
#ifndef _3DOBJCUR_H
#define _3DOBJCUR_H

#include <3dgeobuf.h>
#include <3dobjdb.h>
#include <3dobject.h>
#include <inst3d.h>
#include <matrix.h>
#include <obj3d.h>
#include <rgb.h>
#include <vector.h>

extern VIEWPOINT object_3d_projection_matrix;
extern VIEWPOINT current_3d_viewing_matrix;
extern TRANSLUCENT_OBJECT object_3d_translucent_surfaces[1024];
extern VIEWPOINT current_3d_world_view_matrix;
extern VECTOR current_object_3d_scale_vector;
extern char *current_object_3d_surface_point_normals;
extern RGB_COLOUR object_3d_surface_rgba;
extern OBJECT_3D_INSTANCE *object_3d_slot;
extern TEXTURE *current_object_3d_texture;
extern int object_3d_track_speculars_enabled;
extern VECTOR *current_object_3d_relative_position;
extern RGB_COLOUR current_object_3d_surface_specular_colour;
extern int current_object_3d_texture_transform_index;
extern unsigned short *current_object_3d_strip_data;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_dark_texture;
extern float current_object_3d_intensity;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_shadow_texture;
extern float current_object_3d_surface_translucency;
extern RGB_COLOUR object_3d_track_specular_colour;
extern TRANSLUCENT_OBJECT *current_object_3d_translucent_surfaces;
extern OBJECT_3D_SURFACE *current_object_3d_surface;
extern int object_3d_specular_enabled;
extern object_3d_id_number object_3d_geometry_id;
extern VIEWPOINT *current_object_3d_vp_ptr;
extern OBJECT_3D_ENVIRONMENT_LIGHT object_3d_environment_light;
extern char *object_3d_surface_point_diffuse;
extern char *current_object_3d_surface_point_shadow_texture_list;
extern int object_3d_specular_active;
extern char *current_object_3d_surface_point_dark_texture_list;
extern int object_3d_transparent_surface_index;
extern char *current_object_3d_surface_blend_factor_list;
extern unsigned short *current_object_3d_faces;
extern char *current_object_3d_surface_points;
extern char *current_object_3d_surface_point_texture_list;
extern char *object_3d_surface_point_bone_list;

#endif
