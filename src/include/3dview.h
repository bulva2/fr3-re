/* \modules5\3d\3dview.c: the view of a 3d environment: viewpoint, viewport, view cone, light and fog modes. Header name is
   ours; names are FR2's, except the last function's. */
#ifndef _3DVIEW_H
#define _3DVIEW_H

#include <3denvset.h>
#include <vector.h>

#define LIGHTMODE_3D_1 1
#define LIGHTMODE_3D_2 2

#define FOGMODE_3D_1 1
#define FOGMODE_3D_2 2

extern VIEWPOINT *visual_3d_vp;

extern void set_3d_viewpoint(ENV_3D *env, VIEWPOINT *vp);
extern void set_3d_viewport(ENV_3D *env, float xmin, float ymin, float xmax, float ymax);
extern void set_3d_view_distances(ENV_3D *env, float yonder, float hither, float zbuffer_zmin, float zbuffer_zmax);
extern void set_3d_origin(ENV_3D *env, float xorigin, float yorigin);
extern void set_3d_viewcone(ENV_3D *env, float width, float height, float width_view_angle, float height_view_angle,
	int approximation);
extern void set_3d_lightmode(ENV_3D *env, int mode);
extern void set_3d_fogmode(ENV_3D *env, int mode);
extern void set_3d_fog_distances(ENV_3D *env, float fog_start, float fog_end);
extern VIEWPOINT *get_3d_viewpoint(ENV_3D *env);
extern void get_3d_viewport(ENV_3D *env, float *xmin, float *ymin, float *xmax, float *ymax);
extern void get_3d_view_distances(ENV_3D *env, float *yonder, float *hither);
extern void get_3d_origin(ENV_3D *env, float *xorigin, float *yorigin);
extern int get_3d_lightmode(ENV_3D *env);
extern int get_3d_fogmode(ENV_3D *env);
extern void get_3d_fog_distances(ENV_3D *env, float *fog_start, float *fog_end);
extern void realise_3d_clip_extents(ENV_3D *env);
extern void realise_3d_lightmode(ENV_3D *env);
extern void realise_3d_viewpoint(ENV_3D *env);
extern void realise_3d_fogmode(ENV_3D *env);
extern int get_2d_screen_coordinates_from_3d_world_position(VECTOR *screen, VECTOR world);
extern int get_2d_screen_coordinates_from_3d_view_position(VECTOR *screen, VECTOR view_position);

#endif
