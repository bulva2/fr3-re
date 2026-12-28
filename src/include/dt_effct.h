/* dt_effct.c: what a director's camera does to the picture: motion blur after a camera change, heat haze and depth of field, which
   depend on the camera's distance to its subject and its field of view. Header name is ours. */
#ifndef DT_EFFCT_H
#define DT_EFFCT_H

#include <entity.h>

extern int get_director_camera_depth_of_field(ENTITY *director, float *intensity, float *depth);
extern int get_director_camera_heat_haze(ENTITY *director, float *intensity);

#endif
