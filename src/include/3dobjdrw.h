/* \modules5\3d\pc\3dobject.c: drawing a 3D object: its surfaces, matrices, lights and drawing states. Header name is ours. */
#ifndef _3DOBJDRW_H
#define _3DOBJDRW_H

#include <3dobjdb.h>
#include <inst3d.h>
#include <rgb.h>
#include <vector.h>

extern OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);
extern void set_object_3d_surface_streams(int lit, char **data);
extern void set_3d_world_view_matrix(VIEWPOINT *vp, VIEWPOINT *view, VECTOR *scale, VECTOR *position);
extern void reset_object_3d_lights(void);
extern void set_object_3d_projection_matrices(int perspective);
extern void set_object_3d_unread_flag_a(int enabled);
extern void set_object_3d_unread_flag_j(int enabled);
extern void set_object_3d_track_speculars_enabled(int enabled);
extern void set_object_3d_unread_flag_b(int enabled);
extern void set_shader_colour_constants(void);
extern void set_shader_reflection_constants(void);
extern void set_d3d_reflection_material(void);
extern void set_shader_specular_constants(void);
extern VIEWPOINT *get_object_3d_texture_transform(OBJECT_3D_INSTANCE *instance, int transform);
extern void set_object_3d_texture_transforms(OBJECT_3D_INSTANCE *instance, int fixed_function);
extern void set_shader_bone_constants(OBJECT_3D_INSTANCE *instance);
extern void set_object_3d_cull_mode(int mode);
extern void set_object_3d_culling_reversed(int enabled);
extern void set_object_3d_track_specular_colour(RGB_COLOUR colour);

#endif
